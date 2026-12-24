#!/usr/bin/env python3
"""analysis.py -- integrations/threadx/canon_threadx.h read by the static
analyzers that read the library's other headers (VERIFY-332).

3 · Static analysis & coverage reads those. This one needs ThreadX's
headers, so adapter.py calls the functions here, on the leg that has just
built ThreadX's port, with the options its test is compiled with. Each
returns what it found, for the leg's notice, and what fails the leg, None
if nothing does.

misra(), on every leg but Windows', is MISRA C:2012 by Cppcheck's addon, as 3's misra
job uses it: a check of the rules the addon knows, not a certified one.
Cppcheck reads the header with the leg's include directories and
definitions and the macros its GCC predefines, so against that port's own
headers and in the branches that build takes: with contracts on, under
CANON_NO_REQUIRE, and under CANON_LIFETIME_DEBUG. Two of the addon's rules
are off, both advisory and both deviations of the library's: 15.5, one
exit a function (MISRA-DEV-001), and 2.5, macros nothing uses
(MISRA-DEV-002; here CANON_THREADX_POOL_BYTES, which is for the
application). No comment in the header can turn one off: Cppcheck is not
told to obey them. What it finds in the headers this one includes is
printed, not counted: 3's misra job reads Canon-C's, and ThreadX's are
ThreadX's.

A scan that has read nothing finds nothing either, so each is done twice:
on the header, and on a copy with a violation planted in each of its
functions, a CHAR given to a UINT (rule 10.3). The leg fails unless every
one is found: Cppcheck then read each function, and knew ThreadX's types.

Cppcheck's own errors and warnings in the header, from the same scans,
fail the leg too, as they fail 3's static-analysis job elsewhere.

others(), on the Linux legs, is what else reads the library's headers
there: GCC's -fanalyzer, clang --analyze, and clang-tidy, with the
repository's .clang-tidy and with its CERT C checks (cert-*-c). They read a
header through the programs that include it: the test, both ways,
outside_test.c at each of its places, and the examples. A finding in a
header of Canon-C's, or where a program uses one of its macros, fails the
leg; those in the programs' own code are printed, not counted.

visual_c(), on the Windows legs, is Visual C++'s /analyze, which reads the
library's other headers in 3's msvc-analyze job (VERIFY-345). It reads them
through the same programs, and ThreadX's and Windows' headers as external
ones, of which it says nothing. A finding in a header of Canon-C's fails the
leg. The control is the test once more with a copy of the header that writes
through a null pointer in canon_threadx_init(), which the test calls: the leg
fails unless that is found there.
"""
import collections
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'cert'))
import cert_check  # noqa: E402

HEADER = os.path.join(ROOT, 'integrations', 'threadx', 'canon_threadx.h')
DEVIATIONS = ('15.5', '2.5')    # MISRA-DEV-001, MISRA-DEV-002
CONFIGURATIONS = (('contracts on', []), ('CANON_NO_REQUIRE', ['-DCANON_NO_REQUIRE']),
                  ('CANON_LIFETIME_DEBUG', ['-DCANON_LIFETIME_DEBUG']))
MESSAGE = re.compile(r'^(?P<path>[^\s:][^:]*):(?P<line>\d+):\d+: (?P<severity>\w+): .*'
                     r'\[(?P<id>[^\]]+)\]$')
SERIOUS = ('error', 'warning', 'performance', 'portability')
FUNCTION = re.compile(r'^static inline [^;{}]*\{\n', re.M)
PLANT = "    { const UINT canon_planted = (CHAR)'p'; (void)canon_planted; }\n"
PLANTED = 'misra-c2012-10.3'
READ = '|'.join((*cert_check.LIBRARY, 'tools/threadx', 'docs/threadx'))
# Visual C++'s line for a finding of /analyze: FILE(LINE[,COL]) : warning
# C6011: MESSAGE. The file may hold parentheses, "Program Files (x86)".
CL_FINDING = re.compile(r'^\s*(?P<path>[^\r\n]+?)\((?P<line>\d+)(?:,\d+)?\)\s*:\s*warning\s+'
                        r'(?P<id>C(?:6|26|28)\d{3})\s*:\s*(?P<message>.*?)\s*$', re.M)
INIT = '    contract_set_handler(canon_threadx_contract_handler);\n'
NULL_WRITTEN = '    { int* canon_planted = NULL; *canon_planted = 1; }\n'


def output(cmd, what):
    """What cmd prints, both streams; it must exit 0."""
    proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                          errors='replace')
    if proc.returncode != 0:
        print(proc.stdout, flush=True)
        raise RuntimeError(f'{what}: exit {proc.returncode}')
    return proc.stdout


def version(tool):
    return re.search(r'\d+\.\d+\.\d+', output([tool, '--version'], f'{tool} --version')).group(0)


def predefined(cc, flags):
    """The macros cc has defined before it reads a file, those of flags
    among them, as -D options, and the size of its pointers in bits. Left
    out are those with parameters, which Cppcheck's -D cannot give, and the
    standard's own, which its --std gives."""
    text = output([cc, *flags, '-std=c99', '-O2', '-dM', '-E', '-x', 'c', os.devnull],
                  f"{cc}'s predefined macros")
    macros = dict(re.findall(r'^#define (\w+)(?: (.*))?$', text, re.M))
    return ([f'-D{name}={value}' for name, value in macros.items()
             if not name.startswith('__STDC')], 8 * int(macros['__SIZEOF_POINTER__']))


def planted(directory):
    """A copy of the header in directory with PLANT in each of its
    functions, and how many those are."""
    with open(HEADER) as f:
        text = f.read()
    copy, count = FUNCTION.subn(lambda m: m.group(0) + PLANT, text)
    if count != len(re.findall(r'^static inline ', text, re.M)):
        raise RuntimeError("the header's functions are not all found")
    shutil.rmtree(directory, ignore_errors=True)
    os.makedirs(directory)
    path = os.path.join(directory, os.path.basename(HEADER))
    with open(path, 'w') as f:
        f.write(copy)
    return path, count


def scan(path, macros, bits, flags):
    """Cppcheck's messages, those of its MISRA addon among them, on the
    header at path: those in it, and those in what it includes."""
    dirs = [d for a, b in zip(flags, [*flags[1:], '']) if a == '-I' for d in (a, b)]
    text = output(['cppcheck', '--addon=misra', '--enable=style', '--std=c99', '--language=c',
                   f'--platform=unix{bits}', '--suppress=missingIncludeSystem',
                   *[f'--suppress=misra-c2012-{rule}' for rule in DEVIATIONS],
                   *macros, *dirs, path], 'Cppcheck')
    found = [m for m in map(MESSAGE.match, text.splitlines()) if m]
    here = [m for m in found if os.path.abspath(m['path']) == os.path.abspath(path)]
    return here, [m for m in found if m not in here], text


def misra(cc, flags, compiler, directory):
    """The header as cc compiles it with flags, compiler its name for the
    notice; directory is for the copy: (what was found, what fails)."""
    copy, functions = planted(directory)
    rules, serious, elsewhere, seen = set(), set(), collections.Counter(), []
    for name, defines in CONFIGURATIONS:
        macros, bits = predefined(cc, [*flags, *defines])
        here, others_, text = scan(HEADER, macros, bits, flags)
        print(f'Cppcheck, canon_threadx.h, {name}, {len(macros)} macros, unix{bits}:', flush=True)
        for m in here:
            print('  ' + m.group(0), flush=True)
        rules |= {(m['line'], m['id']) for m in here if m['id'].startswith('misra-')}
        serious |= {(m['line'], m['id']) for m in here if m['severity'] in SERIOUS}
        for m in others_:
            elsewhere[f"{os.path.relpath(m['path'], ROOT)} {m['id']}"] += 1
        here, _, text = scan(copy, macros, bits, flags)
        seen.append(len({m['line'] for m in here if m['id'] == PLANTED}))
        if seen[-1] != functions:
            print(text, flush=True)
    print('Not counted, in the headers it includes, over the three: '
          + ('; '.join(f'{k} {n}' for k, n in sorted(elsewhere.items())) or 'nothing'), flush=True)
    counts = f"{', '.join(map(str, seen[:-1]))} and {seen[-1]} of {functions}"
    said = (f"MISRA C:2012 by Cppcheck {version('cppcheck')}'s addon, canon_threadx.h as "
            f"{compiler} compiles it with contracts on, under CANON_NO_REQUIRE and under "
            f"CANON_LIFETIME_DEBUG: {len(rules)} finding(s), rules 15.5 and 2.5 aside "
            f"(MISRA-DEV-001, MISRA-DEV-002); violations planted, one a function: {counts} "
            f"found; Cppcheck's own errors and warnings: {len(serious)}")
    fails = None
    if rules or serious:
        fails = (f"canon_threadx.h has {len(rules)} MISRA finding(s) and {len(serious)} error(s) "
                 f"or warning(s) of Cppcheck's")
    elif set(seen) != {functions}:
        fails = f'Cppcheck does not find each planted violation: {counts}'
    return said, fails


def visual_c(programs, options, compiler, directory):
    """Visual C++'s /analyze on programs, [(source, definitions)], compiled
    with options, compiler its name for the notice; directory is for the
    copy: (what was found, what fails)."""
    def findings(source, more):
        text = output(['cl', *more, *options, '/analyze', '/analyze:WX-', '/analyze:external-',
                       '/analyze:autolog-', '/c', source,
                       f"/Fo{os.path.join(directory, 'analyzed.obj')}"],
                      f'/analyze on {os.path.basename(source)}')
        for m in CL_FINDING.finditer(text):
            path = os.path.realpath(m['path'].strip())
            try:
                path = os.path.relpath(path, os.path.realpath(ROOT))
            except ValueError:              # on another drive
                pass
            yield path, m['line'], m['id'], m['message']

    library, own = set(), set()
    for source, defines in programs:
        for path, line, code, message in findings(source, defines):
            where = library if cert_check.in_library(path) else own
            where.add(f'{path}:{line}: {code}: {message}')
    for where, found in (("Canon-C's headers", library), ("the programs' own code", own)):
        print(f'/analyze, in {where}: {len(found)}', flush=True)
        for finding in sorted(found):
            print('  ' + finding, flush=True)
    with open(HEADER, encoding='utf-8') as f:
        text = f.read()
    if text.count(INIT) != 1:
        raise RuntimeError("the header's canon_threadx_init() is not found")
    copy = os.path.join(directory, 'null')
    shutil.rmtree(copy, ignore_errors=True)
    os.makedirs(copy)
    with open(os.path.join(copy, os.path.basename(HEADER)), 'w', encoding='utf-8') as f:
        f.write(text.replace(INIT, NULL_WRITTEN + INIT))
    seen = {(code, os.path.basename(path))
            for path, _, code, _ in findings(programs[0][0], [f'/I{copy}', *programs[0][1]])}
    control = ('C6011', os.path.basename(HEADER)) in seen
    said = (f"{compiler}'s /analyze, canon_threadx.h and Canon-C's headers it includes, read "
            f"through the test, outside_test.c and the examples, {len(programs)} compiles: "
            f"{len(library)} finding(s), {len(own)} in the programs' own code; the control, a "
            f"null pointer written through in a copy: {'found, C6011' if control else 'not found'}")
    if library:
        return said, f"/analyze has {len(library)} finding(s) in Canon-C's headers"
    return said, None if control else '/analyze does not find the null pointer planted'


def others(programs, flags):
    """The other analyzers on programs, [(source, definitions)], compiled
    with flags: (what was found, what fails)."""
    tidy = ['clang-tidy', '--quiet', '--warnings-as-errors=-*',
            f'--header-filter=^{re.escape(ROOT)}/({READ})/']
    tools = (
        (f"GCC {version('gcc')}'s -fanalyzer", ['gcc', '-fanalyzer', '-c', '-o', os.devnull], []),
        (f"clang --analyze {version('clang')}", ['clang', '--analyze', '-o', os.devnull], []),
        (f"clang-tidy {version('clang-tidy')}", tidy, ['--']),
        ('its CERT C checks', [*tidy, '--checks=-*,cert-*-c'], ['--']),
    )
    said, wrong = [], 0
    for name, command, then in tools:
        library, own = set(), set()
        for source, defines in programs:
            text = output([*command, source, *then, '-std=c99', '-O2', *defines, *flags],
                          f'{name} on {os.path.basename(source)}')
            for path, line, _, message, notes in cert_check.parse(ROOT, text):
                places = [path] + [p for p, _, note in notes if 'macro' in note]
                (library if any(map(cert_check.in_library, places)) else own).add(
                    f'{path}:{line}: {message}')
        for where, found in (("Canon-C's headers", library), ("the programs' own code", own)):
            print(f'{name}, in {where}: {len(found)}', flush=True)
            for finding in sorted(found):
                print('  ' + finding, flush=True)
        said.append(f'{name} {len(library)}')
        wrong += len(library)
    return (f"canon_threadx.h and Canon-C's headers it includes, read through the test, "
            f"outside_test.c and the examples, {len(programs)} compiles; findings: "
            + ', '.join(said),
            f"the analyzers have {wrong} finding(s) in Canon-C's headers" if wrong else None)
