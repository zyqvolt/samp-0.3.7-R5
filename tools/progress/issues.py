#!/usr/bin/env python3
"""GitHub issues for the byte-matching work: claims, releases, and keeping issues in step with the compare.

One issue per object file ("Match <object> (...)", label `matching`), plus `root-cause` issues.
A claim is a comment on the issue that starts with "Claimed." ; a release is one that starts with "Released.".

  issues.py claims [--stale] [--available]   who holds what, last activity, stale claims (7 days)
  issues.py release N [--note "..."] [--post] [--tsv functions.tsv]
                                             "Released." comment saying what is left in the object
  issues.py sync functions.tsv [--apply]     close issues whose object fully matches, refresh the function
                                             tables, open issues for objects that have none, sync `claimed` labels

Needs the GitHub CLI (`gh`) logged in. Without --apply / --post nothing is changed, only printed.
"""
import collections, csv, datetime, hashlib, json, re, subprocess, sys

REPO = "zyqvolt/samp-0.3.7-R5"
STALE_DAYS = 7
SKIP_AREAS = {"Windows import stubs", "LZMA"}
AREA_LABEL = {"SA-MP client": "area:client", "RakNet": "area:raknet", "DXUT": "area:dxut", "Detours": "area:detours"}
TITLE_RE = re.compile(r"^Match (\S+) \(")


def gh(*args, input=None):
    p = subprocess.run(["gh", *args], capture_output=True, text=True, input=input)
    if p.returncode:
        sys.exit(f"gh {' '.join(args[:3])}: {p.stderr.strip()}")
    return p.stdout


def ghjson(*args):
    return json.loads(gh(*args) or "null")


def now():
    return datetime.datetime.now(datetime.timezone.utc)


def ts(s):
    return datetime.datetime.fromisoformat(s.replace("Z", "+00:00"))


def open_issues(state="open"):
    return ghjson("issue", "list", "-R", REPO, "--state", state, "--limit", "1000",
                  "--json", "number,title,labels,body,comments,updatedAt")


def claim_state(issue):
    """(claimant, claimed_at, last_activity) from the issue's comments; claimant None if free."""
    who = at = None
    last = None
    for c in issue.get("comments", []):
        body = c["body"].lstrip()
        t = ts(c["createdAt"])
        if body.startswith("Claimed"):
            m = re.match(r"Claimed\.?\s*(?:\(([^)]+)\))?", body)
            who, at = (m.group(1) if m and m.group(1) else c["author"]["login"]), t
        elif body.startswith("Released"):
            who = at = None
        last = t
    return who, at, last


def pr_activity():
    """issue number -> latest update of a PR titled '#N: ...' or saying Closes/Part of #N."""
    out = {}
    for pr in ghjson("pr", "list", "-R", REPO, "--state", "all", "--limit", "300", "--json", "title,body,updatedAt"):
        nums = set(re.findall(r"^#(\d+)", pr["title"])) | set(re.findall(r"(?:Closes|Part of|Fixes)\s+#(\d+)", pr["body"] or "", re.I))
        for n in nums:
            t = ts(pr["updatedAt"])
            out[int(n)] = max(out.get(int(n), t), t)
    return out


def unmatched(tsv):
    rows = [r for r in csv.DictReader(open(tsv), delimiter="\t") if not r["original_va"]]
    rows = [r for r in rows if r["area"] not in SKIP_AREAS and not r["name"].startswith(("__ehhandler", "$L", "_$E"))]
    by = collections.defaultdict(list)
    for r in rows:
        by[r["object"]].append(r)
    return by


def table(rs, limit=80):
    rs = sorted(rs, key=lambda r: -float(r["guess_similarity"] or 0))
    out = ["| function | size | R5 guess | similarity |", "|---|---:|---|---:|"]
    for r in rs[:limit]:
        g = ("0x" + r["guess_va"]) if r["guess_va"] else "—"
        out.append(f"| `{r['name']}` | {r['size']} | {g} | {r['guess_similarity'] or '—'} |")
    if len(rs) > limit:
        out.append(f"| … {len(rs) - limit} more | | | |")
    return "\n".join(out)


def sig(rs):
    key = "\n".join(sorted(f"{r['name']}|{r['guess_va']}" for r in rs))
    return hashlib.sha1(key.encode()).hexdigest()[:12]


def is_crt(obj):
    return obj.startswith(("libcmt", "libcpmt", "oldnames"))


def issue_body(obj, rs):
    tot = sum(int(r["size"]) for r in rs)
    near = sum(1 for r in rs if float(r["guess_similarity"] or 0) >= 0.85)
    return f"""Make the functions of **`{obj}`** byte-match SA-MP 0.3.7-R5.

**Unmatched:** {len(rs)} functions, {tot} bytes ({near} with ≥ 0.85 similarity to their R5 guess — start there).

**Claim it** with a comment starting with `Claimed.` before you start, and release it with `Released.` (or
`tools/progress/issues.py release N --post`) when you stop. Read `CONTRIBUTING.md` first.
Per function: `tools/progress/check.sh '<decorated name>'`; the full compare total must not go down.
Open the PR as `#<this issue>: ...` with `Part of #<this issue>`, or `Closes #<this issue>` when the last function matches.

"R5 guess" is the best-matching original address found by the tools (can be wrong when similarity is low).

<!-- functions {sig(rs)} -->
{table(rs)}
<!-- /functions -->
"""


def title(obj, rs):
    return f"Match {obj} ({len(rs)} functions, {sum(int(r['size']) for r in rs)} bytes)"


def cmd_claims(args):
    acts = pr_activity()
    rows = []
    for i in open_issues():
        who, at, last = claim_state(i)
        last = max([t for t in (last, acts.get(i["number"])) if t] or [ts(i["updatedAt"])])
        rows.append((i, who, at, last))
    if "--available" in args:
        for i, who, at, last in rows:
            if not who:
                print(f"#{i['number']:<4} {i['title']}")
        return
    for i, who, at, last in rows:
        if not who:
            continue
        stale = (now() - last).days >= STALE_DAYS
        if "--stale" in args and not stale:
            continue
        print(f"#{i['number']:<4} {who:<16} claimed {at:%Y-%m-%d}  last activity {last:%Y-%m-%d}{'  STALE' if stale else ''}  {i['title']}")


def cmd_release(args):
    n = int(args[0])
    note = args[args.index("--note") + 1] if "--note" in args else ""
    tsv = args[args.index("--tsv") + 1] if "--tsv" in args else "functions.tsv"
    i = ghjson("issue", "view", str(n), "-R", REPO, "--json", "title")
    m = TITLE_RE.match(i["title"])
    body = "Released."
    if m:
        rs = unmatched(tsv).get(m.group(1), [])
        body += f" `{m.group(1)}` has {len(rs)} unmatched functions left."
        if rs:
            body += "\n\n" + table(rs, 40)
    if note:
        body += f"\n\n**Note:** {note}"
    print(body)
    if "--post" in args:
        gh("issue", "comment", str(n), "-R", REPO, "--body-file", "-", input=body)
        gh("issue", "edit", str(n), "-R", REPO, "--remove-label", "claimed")


def cmd_sync(args):
    tsv = args[0]
    apply = "--apply" in args
    head = subprocess.run(["git", "rev-parse", "--short", "HEAD"], capture_output=True, text=True).stdout.strip()
    by = unmatched(tsv)
    issues = open_issues()
    have = {}
    for i in issues:
        m = TITLE_RE.match(i["title"])
        labels = {l["name"] for l in i["labels"]}
        who, _, _ = claim_state(i)
        if ("claimed" in labels) != bool(who):
            print(f"#{i['number']}: {'add' if who else 'remove'} label claimed")
            if apply:
                gh("issue", "edit", str(i["number"]), "-R", REPO, "--add-label" if who else "--remove-label", "claimed")
        if not m or is_crt(m.group(1)):
            continue
        obj = m.group(1)
        have[obj] = i
        rs = by.get(obj, [])
        if not rs:
            print(f"#{i['number']}: {obj} fully matches -> close")
            if apply:
                gh("issue", "close", str(i["number"]), "-R", REPO, "--comment",
                   f"All functions of `{obj}` match R5 as of {head}. Closing.")
            continue
        new_title = title(obj, rs)
        new_body = issue_body(obj, rs)
        if new_title != i["title"] or f"<!-- functions {sig(rs)} -->" not in i["body"]:
            print(f"#{i['number']}: refresh ({i['title']} -> {new_title})")
            if apply:
                gh("issue", "edit", str(i["number"]), "-R", REPO, "--title", new_title, "--body-file", "-", input=new_body)
    for obj, rs in sorted(by.items(), key=lambda kv: -sum(int(r["size"]) for r in kv[1])):
        if obj in have or is_crt(obj):
            continue
        labels = ["matching", AREA_LABEL.get(rs[0]["area"], "area:client")]
        if sum(int(r["size"]) for r in rs) < 600:
            labels.append("good first issue")
        print(f"new issue: {title(obj, rs)}")
        if apply:
            gh("issue", "create", "-R", REPO, "--title", title(obj, rs), "--body-file", "-",
               *sum((["--label", l] for l in labels), []), input=issue_body(obj, rs))


def main(argv):
    if len(argv) < 2:
        sys.exit(__doc__)
    cmd, args = argv[1], argv[2:]
    {"claims": cmd_claims, "release": cmd_release, "sync": cmd_sync}.get(cmd, lambda a: sys.exit(__doc__))(args)


if __name__ == "__main__":
    main(sys.argv)
