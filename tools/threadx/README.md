# ThreadX: the kernel Canon-C's ThreadX work builds against

Canon-C's ThreadX integration ('92 on the to-do list; the guide will be
`docs/threadx/`) is built and tested against Eclipse ThreadX itself, at
one commit, pinned here (VERIFY-320):

| | |
|---|---|
| repository | https://github.com/eclipse-threadx/threadx (MIT) |
| release | v6.5.2.202603, the author's choice of 2026-12-21; its hotfix tag `v6.5.2.202603b_rel`, 2026-11-01 |
| commit | `b2868c3d2849aab95d04cedcf8885d3f81798c86` |
| manifest | `ca4eb48f1316f5224f7694f189e58af81525f2548adb2aac8353622b53d9acc2`, 9028 files |

`threadx.py fetch DEST` fetches that commit by its hash, so a tag moved
later changes nothing, checks it out, and checks the commit and the
manifest: a SHA-256 over one line for each file, sorted by path, of its
mode, the SHA-256 of its content as git stores it, and its path. The
content is read from git's objects, not from the checkout, which
`.gitattributes` changes for 195 files (`*.bat` and `*.sln`, CRLF), so the
manifest is the same wherever it is computed. `threadx.py manifest DIR`
computes it for a checkout, as it was computed here from a clone of the
tag, two ways (from git's objects, and from the checked-out files with
git's bytes for those 195), with the same result. `threadx.py tag` asks
the repository which commit the tag names now.

Nothing of ThreadX is run or built where this was written: CI measures
first. `20 · ThreadX` fetches and builds it, by
`tools/probes/verify-320/threadx_probe.py` (VERIFY-320).
