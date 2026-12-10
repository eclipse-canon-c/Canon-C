#!/usr/bin/env python3
"""
cpachecker.py -- tools/cbmc/'s harnesses under CPAchecker, a second model
checker (VERIFY-229).

CBMC (tools/cbmc/) unrolls each loop to a bound and decides a claim with a
SAT solver. CPAchecker reaches its verdicts by other methods, predicate
abstraction, k-induction and interpolation among them, in a portfolio its
default configuration chooses; it shares no code with CBMC. Where both
report a claim true, two tools built apart vouch for it. CPAchecker reads
the harnesses CBMC reads, unchanged: each unit of tools/cbmc/ is
preprocessed here with shim.h first, which writes CBMC's idioms in
SV-COMP's, and each harness_<function> and the unit's control_false_claim
is CPAchecker's entry function in turn:

    tools/cbmc/bits.c   core/primitives/bits.h's eighteen functions, on
                        the fallback WP proves (CANON_BITS_FORCE_FALLBACK)

CPAchecker 4.3, announced on 2026-11-19, is not in Ubuntu's archive.
"fetch" takes its archive from its Zenodo record, RECORD, whose files
cannot change once published: it reads the record, downloads the one
archive the record lists, its zip if it lists others too, checks it
against the MD5 the record gives, prints its size, MD5 and SHA-256, and
unpacks it (the author's choice, 2026-12-11). CPAchecker runs on the
runner's Java: Temurin 25, or 21 where the runner has no 25.

"run" gives CPAchecker each harness of a unit on each of its paths, with
its default configuration and specification, "Assertion": no call of
__assert_fail reachable, which shim.h makes of each failed
__CPROVER_assert. At x86_64's LP64 (--64), within LIMIT of CPU time and
HEAP of Java heap a harness. A harness's verdict is CPAchecker's
"Verification result": TRUE, no failed claim reachable; FALSE, one is;
UNKNOWN, undecided; or none, CPAchecker having stopped without one. The
control's must be FALSE.

Run 1 measures (VERIFY-229): with --report-only, "run" reports each
verdict and exits 0 whatever they are, and the next record pins them.
Without it, a harness not TRUE or a control not FALSE fails the run.

    python3 tools/cpachecker/cpachecker.py fetch DIR
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/bits.c --tool DIR [--report-only]

"run" writes each unit's preprocessed source and each harness's output to
cpachecker_out/, run from the repository's root.
"""
import glob
import hashlib
import json
import os
import re
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SHIM = os.path.join(HERE, 'shim.h')
OUT = 'cpachecker_out'
ZENODO = 'https://zenodo.org'
RECORD = '24339049'      # "CPAchecker Release 4.3 (unix)"
ARCHIVES = ('.zip', '.tar.bz2', '.tar.gz', '.tar.xz')
JAVAS = ('25', '21')     # the runner's Temurin, newest first
LIMIT = '300s'           # CPU time a harness, CPAchecker's --timelimit
HEAP = '6000M'
WALL = 900               # seconds a harness, should CPAchecker's own limit not stop it
UNITS = {
    'tools/cbmc/bits.c': {
        'header': 'core/primitives/bits.h',
        'paths': {'fallback': ['-DCANON_BITS_FORCE_FALLBACK']},
    },
}
PREPROCESS = ['gcc', '-E', '-P', '-std=c99', '-include', SHIM,
              '-I', os.path.join(ROOT, 'core', 'primitives'), '-I', os.path.join(ROOT, 'core'),
              '-I', ROOT]
OPTIONS = ['--64', '--timelimit', LIMIT, '--heap', HEAP]
HARNESS = re.compile(r'^void (harness_\w+)\(void\)', re.M)
CONTROL = re.compile(r'^void (control_\w+)\(void\)', re.M)
VERDICT = re.compile(r'^Verification result: (TRUE|FALSE|UNKNOWN)\b.*$', re.M)


def fail(msg):
    print(f'cpachecker: {msg}', flush=True)
    print(f'::error title=cpachecker::{msg}', flush=True)
    sys.exit(1)


def get(url, dest=None):
    """The body at url, or with dest its bytes written there: (size, MD5,
    SHA-256). Four tries."""
    req = urllib.request.Request(url, headers={'User-Agent': 'Canon-C CI (tools/cpachecker)',
                                               'Accept': '*/*' if dest else 'application/json'})
    last = None
    for attempt in range(4):
        try:
            with urllib.request.urlopen(req, timeout=120) as r:
                if dest is None:
                    return r.read()
                md5, sha, size = hashlib.md5(), hashlib.sha256(), 0
                with open(dest, 'wb') as f:
                    while True:
                        chunk = r.read(1 << 20)
                        if not chunk:
                            break
                        f.write(chunk)
                        md5.update(chunk)
                        sha.update(chunk)
                        size += len(chunk)
                return size, md5.hexdigest(), sha.hexdigest()
        except (urllib.error.URLError, OSError) as e:
            last = e
            print(f'cpachecker fetch: {url}: {e}; try {attempt + 1} of 4', flush=True)
            time.sleep(15 * (attempt + 1))
    fail(f'fetch: {url}: {last}')


def record_files(meta):
    """The files a Zenodo record lists, as its API gives them: a list, or
    InvenioRDM's entries."""
    files = meta.get('files') or []
    if isinstance(files, dict):
        files = files.get('entries') or []
        if isinstance(files, dict):
            files = list(files.values())
    return files


def fetch(dest):
    meta = json.loads(get(f'{ZENODO}/api/records/{RECORD}'))
    md = meta.get('metadata') or {}
    title, version = md.get('title', meta.get('title', '?')), md.get('version', '?')
    published = md.get('publication_date', '?')
    files = record_files(meta)
    print(f'Zenodo record {RECORD}: "{title}", version {version}, published {published}; its files: '
          + ', '.join(f"{f.get('key')} ({f.get('size')} bytes, {f.get('checksum')})" for f in files),
          flush=True)
    archives = [f for f in files if str(f.get('key', '')).endswith(ARCHIVES)]
    zips = [f for f in archives if str(f['key']).endswith('.zip')]
    if len(zips) == 1:
        archives = zips
    if len(archives) != 1:
        fail(f'record {RECORD} lists {len(archives)} archive(s), not one zip or one other')
    key, size, checksum = archives[0]['key'], archives[0].get('size'), archives[0].get('checksum', '')
    algo, _, want = str(checksum).partition(':')
    if algo != 'md5' or not want:
        fail(f'record {RECORD} gives {key} no MD5: "{checksum}"')
    os.makedirs(dest, exist_ok=True)
    path = os.path.join(dest, os.path.basename(key))
    url = f'{ZENODO}/records/{RECORD}/files/{urllib.parse.quote(key)}?download=1'
    start = time.time()
    got, md5, sha = get(url, dest=path)
    if md5 != want.lower():
        fail(f'{key}: MD5 {md5}, where record {RECORD} gives {want}')
    if size is not None and got != size:
        fail(f'{key}: {got} bytes, where record {RECORD} gives {size}')
    print(f'{key}: {got} bytes in {time.time() - start:.0f} s, MD5 {md5}, the record\'s; '
          f'SHA-256 {sha}', flush=True)
    print(f'::notice title=cpachecker fetch::{key} from Zenodo record {RECORD} ("{title}"), '
          f'{got} bytes, MD5 the record\'s, SHA-256 {sha}', flush=True)
    unpack = (['unzip', '-q', path, '-d', dest] if key.endswith('.zip')
              else ['tar', '-xf', path, '-C', dest])
    r = subprocess.run(unpack, capture_output=True, text=True)
    if r.returncode != 0:
        fail(f'{" ".join(unpack[:2])} {key}: exit {r.returncode}: {(r.stderr or r.stdout).strip()[:300]}')
    os.remove(path)
    print(f'unpacked: {launcher(dest)}', flush=True)


def launcher(tool):
    found = sorted(glob.glob(os.path.join(tool, '*', 'bin', 'cpachecker'))
                   + glob.glob(os.path.join(tool, '*', 'scripts', 'cpa.sh')))
    if not found:
        fail(f'no bin/cpachecker nor scripts/cpa.sh under {tool}')
    return found[0]


def java_env():
    """The environment CPAchecker runs in, its java, and where that is
    from: the runner's newest Temurin of JAVAS, else the java on PATH."""
    for v in JAVAS:
        home = os.environ.get(f'JAVA_HOME_{v}_X64', '')
        java = os.path.join(home, 'bin', 'java')
        if home and os.path.isfile(java):
            env = dict(os.environ, JAVA_HOME=home, JAVA=java)
            env['PATH'] = os.path.join(home, 'bin') + os.pathsep + env.get('PATH', '')
            return env, java, f'JAVA_HOME_{v}_X64'
    return dict(os.environ), 'java', 'the java on PATH'


def first_line(cmd, env):
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, errors='replace', env=env, timeout=300)
    except (OSError, subprocess.TimeoutExpired) as e:
        return f'{cmd[0]}: {e}'
    lines = [l.strip() for l in (r.stdout + r.stderr).splitlines()
             if l.strip() and not l.startswith('Picked up ')]
    return lines[0] if lines else f'{cmd[0]}: no output, exit {r.returncode}'


def run_one(tool, source, workdir, name, env):
    """One entry function: (verdict or None, its line or the last output
    line, seconds)."""
    os.makedirs(workdir, exist_ok=True)
    cmd = [tool, *OPTIONS, '--entry-function', name, source]
    start = time.time()
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, errors='replace', env=env,
                           cwd=workdir, timeout=WALL)
        text = r.stdout + r.stderr
    except subprocess.TimeoutExpired as e:
        text = ''.join(x.decode('utf-8', 'replace') if isinstance(x, bytes) else (x or '')
                       for x in (e.stdout, e.stderr))
        text += f'\ncpachecker.py: stopped after {WALL} s\n'
    seconds = round(time.time() - start, 1)
    with open(os.path.join(workdir, 'log.txt'), 'w', encoding='utf-8') as f:
        f.write(' '.join(cmd) + '\n\n' + text)
    m = VERDICT.search(text)
    if m:
        return m.group(1), m.group(0).strip(), seconds
    lines = [l.strip() for l in text.splitlines() if l.strip()]
    return None, (lines[-1] if lines else 'no output'), seconds


def run(unit, tool_dir, report_only):
    if unit not in UNITS:
        fail(f'{unit} is not a unit: {", ".join(UNITS)}')
    tool = launcher(tool_dir)
    env, java, where = java_env()
    header = UNITS[unit]['header']
    version = first_line([tool, '--version'], env)
    jvm = first_line([java, '-version'], env)
    print(f'CPAchecker: {version}', flush=True)
    print(f'Java: {jvm} ({where})', flush=True)
    print(f'its preprocessor: {first_line(["gcc", "--version"], env)}', flush=True)
    print(f'Options: {" ".join(OPTIONS)}, the default configuration and specification', flush=True)
    print(f'::notice title=cpachecker tool::{version}; Java: {jvm} ({where})', flush=True)
    text = open(os.path.join(ROOT, unit), encoding='utf-8').read()
    names = HARNESS.findall(text)
    controls = CONTROL.findall(text)
    stem = os.path.splitext(os.path.basename(unit))[0]
    short = os.path.basename(header)
    bad = 0
    os.makedirs(OUT, exist_ok=True)
    for path, flags in UNITS[unit]['paths'].items():
        source = os.path.abspath(os.path.join(OUT, f'{stem}-{path}.i'))
        r = subprocess.run([*PREPROCESS, *flags, os.path.join(ROOT, unit), '-o', source],
                           capture_output=True, text=True)
        if r.returncode != 0:
            fail(f'gcc -E {unit} ({path}): {(r.stderr or r.stdout).strip()[:300]}')
        start = time.time()
        counts, slowest = {'TRUE': 0, 'FALSE': 0, 'UNKNOWN': 0, None: 0}, None
        for name in names:
            verdict, line, seconds = run_one(tool, source, os.path.abspath(os.path.join(OUT, f'{stem}-{path}-{name}')),
                                             name, env)
            counts[verdict] += 1
            if slowest is None or seconds > slowest[1]:
                slowest = (name, seconds)
            print(f'{path} {name}: {verdict or "no verdict"}, {seconds} s; {line[:160]}', flush=True)
            bad += verdict != 'TRUE'
        controlled = []
        for name in controls:
            verdict, line, seconds = run_one(tool, source, os.path.abspath(os.path.join(OUT, f'{stem}-{path}-{name}')),
                                             name, env)
            print(f'{path} {name}: {verdict or "no verdict"}, {seconds} s; {line[:160]}', flush=True)
            controlled.append(verdict or 'no verdict')
            bad += verdict != 'FALSE'
        summary = (f'cpachecker {short} {path}: {len(names)} harnesses, {counts["TRUE"]} TRUE, '
                   f'{counts["UNKNOWN"]} UNKNOWN, {counts["FALSE"]} FALSE, {counts[None]} without a verdict; '
                   f'the control {", ".join(controlled) or "absent"}; the slowest {slowest[0]}, '
                   f'{slowest[1]} s; {(time.time() - start) / 60:.1f} minutes' if slowest else
                   f'cpachecker {short} {path}: no harness')
        print(summary, flush=True)
        print(f'::notice title=cpachecker {short} {path}::{summary}', flush=True)
    if report_only:
        print('report only (VERIFY-229): the verdicts block nothing', flush=True)
        return 0
    return 1 if bad else 0


def main(argv):
    if len(argv) >= 3 and argv[1] == 'fetch':
        fetch(argv[2])
        return 0
    if len(argv) >= 5 and argv[1] == 'run' and argv[3] == '--tool':
        return run(argv[2], argv[4], '--report-only' in argv[5:])
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
