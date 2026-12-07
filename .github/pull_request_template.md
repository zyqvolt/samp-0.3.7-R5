<!-- Read CONTRIBUTING.md first. One object (or one root cause) per PR. -->

**Issue:** Part of #N  /  Closes #N   (title: `#N: <what>`)

**Object(s):** `xxx.obj`

**Functions matched:**
- `?Name@Class@@...` — what changed

**Full compare** (`tools/progress/compare.py ... --list functions.tsv`, first two lines):
```
before: matching N
after:  matching M
```

- [ ] Behaviour identical to R5 (no logic changes beyond what R5 does)
- [ ] No `_emit` / byte forcing; no `.vcproj`, compiler option or `tools/progress/` changes
- [ ] Total did not go down
