#!/usr/bin/env python3
"""threadx.py -- the ThreadX Canon-C's ThreadX work builds against, pinned
(VERIFY-320).

    python3 tools/threadx/threadx.py fetch DEST
    python3 tools/threadx/threadx.py manifest DIR
    python3 tools/threadx/threadx.py tag

Eclipse ThreadX (https://github.com/eclipse-threadx/threadx, MIT), at the
release the author chose on 2026-12-21: v6.5.2.202603, its hotfix tag
v6.5.2.202603b_rel of 2026-11-01, commit b2868c3d.

"fetch" makes DEST, which must not exist or be empty, a repository of that
commit alone: it fetches the commit by its hash (git fetch --depth 1), so
what it gets does not depend on the tag, checks it out and checks it twice:
the commit checked out is the pinned one, and so is the manifest of its
files. The manifest is a SHA-256 over one line for each file of the commit,
sorted by path: its mode, the SHA-256 of its content and its path. The
content is read from git's objects, so no checkout filter changes it, and
the files are held by a hash other than git's SHA-1. A submodule's line
would carry its commit; ThreadX's tree has none.

"manifest" prints the manifest of the commit DIR has checked out, and the
number of its files: how the pinned values below were computed, from a
clone of the tag. "tag" prints the commit the tag names now, asked of the
repository (git ls-remote). A tag moved later changes nothing here: the
commit is what is fetched.

Nothing of ThreadX is run or built by this script: what builds it is the
caller's (tools/probes/verify-320/threadx_probe.py, VERIFY-320).
"""
import hashlib
import os
import subprocess
import sys

REPOSITORY = 'https://github.com/eclipse-threadx/threadx'
TAG = 'v6.5.2.202603b_rel'
COMMIT = 'b2868c3d2849aab95d04cedcf8885d3f81798c86'
MANIFEST = 'ca4eb48f1316f5224f7694f189e58af81525f2548adb2aac8353622b53d9acc2'
FILES = 9028


def git(repo, *args, data=None):
    proc = subprocess.run(['git', '-C', repo, *args], input=data,
                          capture_output=True)
    if proc.returncode != 0:
        raise RuntimeError(f'git {" ".join(args[:3])}: '
                           + proc.stderr.decode(errors='replace').strip())
    return proc.stdout


def manifest(repo):
    """The manifest of HEAD's files in repo, and their number."""
    entries = []
    for record in git(repo, 'ls-tree', '-r', '-z', 'HEAD').split(b'\0'):
        if record:
            meta, path = record.split(b'\t', 1)
            mode, kind, obj = meta.split(b' ')
            entries.append((path, mode, kind, obj))
    entries.sort()
    blobs = [obj for _, _, kind, obj in entries if kind == b'blob']
    data = git(repo, 'cat-file', '--batch',
               data=b''.join(obj + b'\n' for obj in blobs))
    digests, pos = {}, 0
    for obj in blobs:
        end = data.index(b'\n', pos)
        name, kind, size = data[pos:end].split(b' ')
        if name != obj or kind != b'blob':
            raise RuntimeError(f'cat-file: {data[pos:end]!r} for {obj!r}')
        start = end + 1
        digests[obj] = hashlib.sha256(data[start:start + int(size)]).hexdigest().encode()
        pos = start + int(size) + 1
    total = hashlib.sha256()
    for path, mode, kind, obj in entries:
        total.update(mode + b' ' + digests.get(obj, obj) + b' ' + path + b'\n')
    return total.hexdigest(), len(entries)


def fetch(dest):
    """DEST made a checkout of COMMIT and checked: (commit, manifest, files)."""
    if os.path.exists(dest) and os.listdir(dest):
        raise RuntimeError(f'{dest} is not empty')
    os.makedirs(dest, exist_ok=True)
    git(dest, '-c', 'init.defaultBranch=main', 'init', '-q')
    git(dest, 'fetch', '-q', '--depth', '1', REPOSITORY, COMMIT)
    git(dest, 'checkout', '-q', '--detach', COMMIT)
    head = git(dest, 'rev-parse', 'HEAD').decode().strip()
    if head != COMMIT:
        raise RuntimeError(f'checked out {head}, not the pinned {COMMIT}')
    digest, files = manifest(dest)
    if (digest, files) != (MANIFEST, FILES):
        raise RuntimeError(f'manifest {digest} of {files} files, not the pinned '
                           f'{MANIFEST} of {FILES}')
    return head, digest, files


def tag():
    """The commit TAG names in the repository now, or None."""
    proc = subprocess.run(['git', 'ls-remote', REPOSITORY, f'refs/tags/{TAG}',
                           f'refs/tags/{TAG}^{{}}'], capture_output=True, text=True)
    if proc.returncode != 0:
        return None
    named = dict(reversed(line.split('\t')) for line in proc.stdout.splitlines() if '\t' in line)
    return named.get(f'refs/tags/{TAG}^{{}}') or named.get(f'refs/tags/{TAG}')


def main(argv):
    try:
        if argv[:1] == ['fetch'] and len(argv) == 2:
            commit, digest, files = fetch(argv[1])
            print(f'{REPOSITORY} {commit}: {files} files, manifest {digest}, the pinned ones')
        elif argv[:1] == ['manifest'] and len(argv) == 2:
            digest, files = manifest(argv[1])
            print(f'{digest} {files}')
        elif argv == ['tag']:
            print(f'{TAG} {tag()}')
        else:
            print(__doc__)
            return 2
    except RuntimeError as e:
        print(f'threadx.py: {e}', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
