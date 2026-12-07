#!/usr/bin/env python3
"""Build queue for agents whose sandbox cannot run Wine.

Server (outside the sandbox, in the checkout):   buildq.py serve [--idle-exit SECONDS]
Client (inside the sandbox, same checkout):      buildq.py check '<decorated name>'
                                                 buildq.py compare
The client writes .buildq/request, the server runs check.sh / the full compare and writes .buildq/result.
Only the fixed commands below can be requested; the request carries a function name, nothing else is executed.
"""
import os, re, subprocess, sys, time, uuid

ROOT = os.path.realpath(os.path.join(os.path.dirname(__file__), "..", ".."))
Q = os.path.join(ROOT, ".buildq")
REQ, RES = os.path.join(Q, "request"), os.path.join(Q, "result")
NAME = re.compile(r"^[A-Za-z0-9_?@$<>.,~*&:]{1,400}$")


def serve(idle_exit):
    os.makedirs(Q, exist_ok=True)
    env = dict(os.environ)
    last = time.time()
    print("buildq: serving", ROOT, flush=True)
    while True:
        if not os.path.exists(REQ):
            if idle_exit and time.time() - last > idle_exit:
                print("buildq: idle, exiting", flush=True); return
            time.sleep(1); continue
        try:
            rid, cmd, arg = open(REQ).read().split("\n", 2)
        except ValueError:
            os.remove(REQ); continue
        os.remove(REQ)
        arg = arg.strip()
        if cmd == "check" and NAME.match(arg):
            argv = [os.path.join(ROOT, "tools/progress/check.sh"), arg]
        elif cmd == "compare":
            argv = ["python3", os.path.join(ROOT, "tools/progress/compare.py"), env["R5_ORIG"],
                    os.path.join(ROOT, "build/binaries/Release/samp.dll"), os.path.join(ROOT, "build/binaries/Release/samp.map"),
                    "--list", env["R5_TSV"], "--ida", env["R5_IDA"]]
        else:
            open(RES + ".tmp", "w").write(f"{rid}\nrejected request\n"); os.replace(RES + ".tmp", RES); continue
        print(f"buildq: {cmd} {arg}", flush=True)
        p = subprocess.run(argv, cwd=ROOT, env=env, capture_output=True, text=True, errors="replace", timeout=1800)
        out = (p.stdout + p.stderr)[-200000:]
        open(RES + ".tmp", "w").write(f"{rid}\n{out}\n[exit {p.returncode}]\n"); os.replace(RES + ".tmp", RES)
        last = time.time()


def client(cmd, arg):
    rid = uuid.uuid4().hex
    while os.path.exists(REQ):
        time.sleep(0.5)
    open(REQ + ".tmp", "w").write(f"{rid}\n{cmd}\n{arg}\n"); os.replace(REQ + ".tmp", REQ)
    t0 = time.time()
    while time.time() - t0 < 1800:
        if os.path.exists(RES):
            data = open(RES).read()
            if data.startswith(rid + "\n"):
                sys.stdout.write(data[len(rid) + 1:]); return
        time.sleep(0.5)
    sys.exit("buildq: no answer from the build server (is it running?)")


if __name__ == "__main__":
    if sys.argv[1:2] == ["serve"]:
        serve(int(sys.argv[sys.argv.index("--idle-exit") + 1]) if "--idle-exit" in sys.argv else 0)
    elif sys.argv[1:2] == ["check"] and len(sys.argv) == 3:
        client("check", sys.argv[2])
    elif sys.argv[1:2] == ["compare"]:
        client("compare", "")
    else:
        sys.exit(__doc__)
