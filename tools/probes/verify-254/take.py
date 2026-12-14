#!/usr/bin/env python3
"""
take.py -- a CPAchecker taken out of a Docker image (VERIFY-254).

    python3 tools/probes/verify-254/take.py IMAGE DIR

Pulls IMAGE, gives its digest and its date as a notice, and copies its
/cpachecker, where sosylab/cpachecker's images keep CPAchecker, a link
there followed, to DIR/cpachecker, where cpachecker.py's --tool DIR and
repro.py's find its launcher, bin/cpachecker or scripts/cpa.sh. The copy
runs on the runner's Java, as 19 · CPAchecker runs 4.3, not on the
image's. It fails where the image cannot be pulled or holds no launcher
there.
"""
import glob
import os
import subprocess
import sys

sys.dont_write_bytecode = True

HOME = '/cpachecker'


def out(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        fail(f'{" ".join(cmd[:3])}: {(r.stderr or r.stdout).strip()[:300]}')
    return r.stdout.strip()


def fail(msg):
    print(f'take.py: {msg}', flush=True)
    print(f'::error title=cpachecker probe image::{msg}', flush=True)
    sys.exit(1)


def main(argv):
    if len(argv) != 3:
        print(__doc__)
        return 2
    image, dest = argv[1], argv[2]
    out(['docker', 'pull', '--quiet', image])
    digest = out(['docker', 'image', 'inspect', '--format', '{{join .RepoDigests ", "}}', image])
    created = out(['docker', 'image', 'inspect', '--format', '{{.Created}}', image])
    cid = out(['docker', 'create', image])
    try:
        os.makedirs(dest, exist_ok=True)
        out(['docker', 'cp', '-L', f'{cid}:{HOME}', os.path.join(dest, 'cpachecker')])
    finally:
        subprocess.run(['docker', 'rm', cid], capture_output=True)
    found = (glob.glob(os.path.join(dest, '*', 'bin', 'cpachecker'))
             + glob.glob(os.path.join(dest, '*', 'scripts', 'cpa.sh')))
    if not found:
        fail(f'{image}: no bin/cpachecker nor scripts/cpa.sh under {HOME}')
    launcher = os.path.relpath(found[0], dest)
    print(f'{image}: {digest}, built {created}; its launcher {launcher}', flush=True)
    print(f'::notice title=cpachecker probe image::{image}: {digest}, built {created}', flush=True)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
