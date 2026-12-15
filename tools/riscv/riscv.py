#!/usr/bin/env python3
"""
riscv.py -- the test suite on bare-metal RISC-V, 32-bit and 64-bit, on
QEMU's virt machine (VERIFY-211), with Ubuntu's toolchain or with
Gaisler's NCC for NOEL-V (VERIFY-276).

`2 · Platforms`' embedded job compiles the headers and tests for RISC-V
32 and 64 on bare metal (RV32IMAC and RV64IMAC, with picolibc); this runs
them. Each test of CMakeLists.txt is built with Ubuntu 24.04's
riscv64-unknown-elf-gcc and picolibc, the embedded job's, with the same
flags, and run on QEMU's virt machine, through semihosting, which carries
its output, the host's files and its exit status. That toolchain is
"ubuntu", the riscv job's; "ncc-1.0.11" is Gaisler's NCC 1.0.11, GCC
10.2.0 and newlib 3.3.0 for NOEL-V, Gaisler's RISC-V core, its tools on
the PATH under the same names, riscv64-unknown-elf-*, its board support
package unused, as no machine of QEMU's has NOEL-V's peripherals (the
gaisler job, VERIFY-276, held to its pins since VERIFY-277): newlib's
start and system calls are the files here, start.S and sys.c, through the
same semihosting, and its memory rv32.ld or rv64.ld. At rv64 start.S maps
the program's addresses, from 0x40000000, onto the virt machine's RAM,
from 0x80000000, with a page of Sv39, and runs it in supervisor mode: a
library compiled for addresses below 2 GB, as NCC 1.0.4's 64-bit ones
were, reaches it there. NCC 1.0.11's libc.a is not so compiled
(VERIFY-276's run); the run is kept as it ran (VERIFY-277). --toolchain
names it, "ubuntu" if not; the first line of the compiler's --version
must be the one named:

    rv32   -march=rv32imac -mabi=ilp32: 32-bit, the integer multiply and
           divide, atomics and compressed instructions, soft float; on
           qemu-system-riscv32. CANON_LIFETIME_NO_ATOMICS: it has no
           lock-free 64-bit atomic.
    rv64   -march=rv64imac -mabi=lp64 -mcmodel=medany: the same at 64
           bits, its code anywhere in the address space; on
           qemu-system-riscv64.

Built at the four build types of CMake: Debug (-O0), Release (-O3),
RelWithDebInfo (-O2) and MinSizeRel (-Os). A test passes when it exits
with status 0, within TIMEOUT seconds. Before the tests, a probe checks
that QEMU carries a program's output and its exit status, and prints the
core's macros as the compiler has them, the machine's ISA register (misa)
as QEMU has it (with NCC, as start.S read it in machine mode), the type
sizes, an unaligned load's result, and whether a file written through
semihosting reads back.

The tests that do not pass are pinned, with the reason, in pins.txt: each
line a test, the toolchains, cores and build types it holds for, and what
the test does there: "not-built", "fails N" (N the lines its output
begins with FAIL), or "times-out", stopped at PINNED_TIMEOUT seconds. A
test the pins do not name must pass. An outcome other than its pin's is a
difference; with ENFORCE, a difference fails the run, unless the run is
--report-only. NCC's outcomes are VERIFY-276's run's, held since
VERIFY-277. A run whose compiler is not the toolchain named, that cannot
configure, whose probe fails, that finds no test, builds none, or builds
a binary that is not RISC-V of the core's width with the soft-float ABI,
compiled with the core's flags, always fails.

    python3 tools/riscv/riscv.py run CORE [BUILD...] [--toolchain T] [--report-only]
    python3 tools/riscv/riscv.py check

CORE is rv32 or rv64, T ubuntu or ncc-1.0.11. "run" writes its builds
and its summaries to riscv_out/, run from the repository's root, with the
toolchain on the PATH. CANON_RV_TITLE, when set, begins its notices'
titles and its legs' lines in place of "riscv": the gaisler job's run
with NCC. CANON_RV_FLAGS and CANON_RV_LINK, which riscv.py sets, give
toolchain.cmake the tests' compile and link. The steps it shares with
tools/msp430/msp430.py and tools/cortexm/cortexm.py are those scripts'.
"check" is 8 · Records': each pin well formed, naming a test of
CMakeLists.txt and a toolchain, no two pins for the same test and leg,
and the support files there.
"""
import json
import os
import re
import shutil
import sys
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'cortexm'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'msp430'))
import cortexm  # noqa: E402  (the steps the runners share)
import msp430   # noqa: E402

PINS = os.path.join(HERE, 'pins.txt')
OUT = 'riscv_out'
TITLE = os.environ.get('CANON_RV_TITLE') or 'riscv'
ENFORCE = True        # from VERIFY-211's run 1: its pins measured before it
TIMEOUT = 120         # seconds a test, under QEMU
PINNED_TIMEOUT = 60   # seconds a test pinned to time out
SHOWN = 6             # differences named in a notice

GCC = 'riscv64-unknown-elf-gcc'
READELF = 'riscv64-unknown-elf-readelf'
OBJDUMP = 'riscv64-unknown-elf-objdump'
CORES = {
    'rv32': {'flags': '-march=rv32imac -mabi=ilp32', 'qemu': 'qemu-system-riscv32',
             'defines': '-DCANON_LIFETIME_NO_ATOMICS', 'class': 'ELF32', 'xlen': '32'},
    'rv64': {'flags': '-march=rv64imac -mabi=lp64 -mcmodel=medany',
             'qemu': 'qemu-system-riscv64', 'defines': '', 'class': 'ELF64', 'xlen': '64'},
}
# The toolchains, and what the first line of their GCC's --version holds:
# Ubuntu 24.04's, with picolibc, and Gaisler's NCC 1.0.11, as VERIFY-270's
# run found it.
TOOLCHAINS = {
    'ubuntu': ' 13.2.0',
    'ncc-1.0.11': '(ncc-v1.0.11) 10.2.0',
}
SPECS = ['--specs=picolibc.specs']
# With ubuntu, picolibc's semihosting start file and library, and its
# linker script, its memory in the virt machine's RAM: the tests' link,
# which toolchain.cmake reads from CANON_RV_LINK, and the probe's.
LINK = ['--oslib=semihost', '--crt0=semihost', '-Wl,--defsym=__flash=0x80000000',
        '-Wl,--defsym=__flash_size=0x1000000', '-Wl,--defsym=__ram=0x81000000',
        '-Wl,--defsym=__ram_size=0x1000000', '-Wl,--defsym=__stack_size=0x40000']
# With NCC, start.S and sys.c built with the core's flags and these: no
# relaxation, which would reach their data from gp, and no jump table,
# whose addresses canon_riscv_fault could not use (sys.c).
SUPPORT_FLAGS = ['-std=c99', '-O2', '-Wall', '-Wextra', '-Werror', '-mno-relax',
                 '-fno-jump-tables']
BUILDS = cortexm.BUILDS
SUPPORT = ('start.S', 'sys.c', 'rv32.ld', 'rv64.ld', 'toolchain.cmake', 'qemu.sh',
           'pins.txt', 'README.md')
PIN = re.compile(r'^(\w+)\s+(\S+)\s+(all|rv32|rv64)\s+(\S+)\s+(not-built|fails|times-out)'
                 r'(?:\s+(\d+))?$')
PROBE = r'''#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    static unsigned char bytes[16];
    unsigned long misa;
    char letters[27];
    char back[8] = "";
    uint32_t word;
    volatile uint32_t *at;
    FILE *f;
    int i, n = 0, files, removed;

    /* The machine ISA register: its top bits the width, the others the
       extensions, a bit for each letter. With NCC, as start.S read it in
       machine mode, the program running in supervisor mode at rv64. */
#if defined(CANON_RV_MISA_FROM_START)
    extern unsigned long canon_riscv_misa;
    misa = canon_riscv_misa;
#else
    __asm__ volatile (".option push\n\t.option arch, +zicsr\n\tcsrr %0, misa\n\t.option pop"
                      : "=r"(misa));
#endif
    for (i = 0; i < 26; i++)
        if (misa & (1ul << i))
            letters[n++] = (char)('a' + i);
    letters[n] = '\0';
    memcpy(bytes + 1, "\x01\x02\x03\x04", 4);
    at = (volatile uint32_t *)(void *)(bytes + 1);   /* an unaligned load */
    word = *at;
    f = fopen("probe.txt", "w+");
    files = f != NULL && fputs("probe", f) >= 0 && fseek(f, 0L, SEEK_SET) == 0
            && fread(back, 1, 5, f) == 5 && memcmp(back, "probe", 5) == 0;
    if (f != NULL)
        fclose(f);
    removed = remove("probe.txt") == 0;
    printf("riscv probe: __riscv_xlen %d, misa %s, long %u, pointer %u, long double %u, "
           "char %s, 64-bit atomic lock-free %d, an unaligned load 0x%08lx, "
           "a file through semihosting %s, remove %s\n",
           (int)__riscv_xlen, letters, (unsigned)sizeof(long), (unsigned)sizeof(void *),
           (unsigned)sizeof(long double),
#if defined(__CHAR_UNSIGNED__)
           "unsigned",
#else
           "signed",
#endif
           (int)__GCC_ATOMIC_LLONG_LOCK_FREE, (unsigned long)word, files ? "yes" : "no",
           removed ? "yes" : "no");
    return 3;
}
'''
PROBE_STATUS = 3

sh, rel, shown, described = cortexm.sh, cortexm.rel, cortexm.shown, cortexm.described
run_test, why_not_built = msp430.run_test, msp430.why_not_built


def qemu(core):
    """The command before a binary: qemu.sh and the core's QEMU."""
    return ['bash', os.path.join(HERE, 'qemu.sh'), CORES[core]['qemu']]


def read_pins():
    """[{line, test, toolchain, core, builds, outcome, fails}], and the problems."""
    pins, problems = [], []
    with open(PINS, encoding='utf-8') as f:
        for n, line in enumerate(f, 1):
            text = line.split('#', 1)[0].strip()
            if not text:
                continue
            m = PIN.match(text)
            if not m:
                problems.append(f'pins.txt:{n}: not "TEST TOOLCHAIN CORES BUILDS OUTCOME '
                                f'[FAILS]"')
                continue
            test, toolchain, core, builds, outcome, fails = m.groups()
            if toolchain != 'all' and toolchain not in TOOLCHAINS:
                problems.append(f'pins.txt:{n}: toolchain "all" or of {", ".join(TOOLCHAINS)}')
                continue
            builds = BUILDS if builds == 'all' else tuple(builds.split(','))
            if any(b not in BUILDS for b in builds):
                problems.append(f'pins.txt:{n}: build types "all" or of {", ".join(BUILDS)}')
                continue
            if (outcome == 'fails') != (fails is not None):
                problems.append(f'pins.txt:{n}: "fails" takes a count of FAIL lines, '
                                f'"not-built" and "times-out" none')
                continue
            pins.append({'line': n, 'test': test, 'toolchain': toolchain, 'core': core,
                         'builds': builds, 'outcome': outcome,
                         'fails': int(fails) if fails is not None else None})
    return pins, problems


def matching(pins, test, toolchain, core, build):
    return [p for p in pins if p['test'] == test and p['toolchain'] in ('all', toolchain)
            and p['core'] in ('all', core) and build in p['builds']]


def expected(pins, test, toolchain, core, build):
    m = matching(pins, test, toolchain, core, build)
    return (m[0]['outcome'], m[0]['fails']) if m else ('passes', None)


def versions(core, toolchain):
    out = []
    for cmd in ([GCC, '--version'], [CORES[core]['qemu'], '--version']):
        r = sh(cmd)
        out.append(r.stdout.splitlines()[0] if r.returncode == 0 and r.stdout
                   else f'{cmd[0]}: not found')
    if toolchain == 'ubuntu':
        r = sh(['dpkg-query', '-W', '-f=${Package} ${Version}', 'picolibc-riscv64-unknown-elf'])
        out.append(r.stdout.strip() if r.returncode == 0 else 'picolibc-riscv64-unknown-elf: ?')
    else:
        r = sh([GCC, '-print-multi-lib'])
        out.append('multilibs: ' + ' '.join(r.stdout.split()) if r.returncode == 0
                   else 'multilibs: ?')
    return out


def facts(core, toolchain):
    """picolibc's version, or newlib's, with whether its printf has long
    long and multibyte support, and the code model of its libc.a: how
    many of its relocations make an absolute address with lui
    (R_RISCV_HI20, medlow); the multilib GCC links, and the core's
    macros."""
    flags = CORES[core]['flags'].split()
    specs = SPECS if toolchain == 'ubuntu' else []
    r = sh([GCC, *flags, *specs, '-E', '-dM', '-x', 'c', '-'], input='#include <stdio.h>\n')
    macros = dict(re.findall(r'^#define (\w+)(?: (.*))?$', r.stdout, re.M))
    keys = ('__riscv_xlen', '__riscv_mul', '__riscv_atomic', '__riscv_compressed',
            '__riscv_float_abi_soft', '__riscv_flen', '__CHAR_UNSIGNED__',
            '__GCC_ATOMIC_INT_LOCK_FREE', '__GCC_ATOMIC_LLONG_LOCK_FREE',
            '__SIZEOF_LONG_DOUBLE__')
    if toolchain != 'ubuntu':
        keys += ('_WANT_IO_LONG_LONG', '_MB_CAPABLE')
    sizes = ', '.join(f'{k} {macros.get(k, "undefined")}' for k in keys)
    multi = sh([GCC, *flags, '-print-multi-directory']).stdout.strip()
    if toolchain == 'ubuntu':
        version = macros.get('__PICOLIBC_VERSION__', '?').strip('"')
        return f'picolibc {version}; libraries {multi or "?"}; {sizes}'
    version = macros.get('_NEWLIB_VERSION', '?').strip('"')
    libc = sh([GCC, *flags, '-print-file-name=libc.a']).stdout.strip()
    r = sh([OBJDUMP, '-r', libc])
    hi20 = len(re.findall(r'\bR_RISCV_HI20\b', r.stdout)) if r.returncode == 0 else '?'
    return (f'newlib {version}; libraries {multi or "?"}; libc.a\'s R_RISCV_HI20 '
            f'relocations {hi20}; {sizes}')


def support(core, out, toolchain):
    """With NCC, start.S and sys.c compiled for the core, and its linker
    script beside them, link.ld; with ubuntu, none: picolibc gives them."""
    if toolchain == 'ubuntu':
        return None
    d = os.path.abspath(os.path.join(out, 'support', core))
    os.makedirs(d, exist_ok=True)
    for src in (os.path.join(HERE, 'start.S'), os.path.join(HERE, 'sys.c')):
        r = sh([GCC, *CORES[core]['flags'].split(), *SUPPORT_FLAGS, '-c', src, '-o',
                os.path.join(d, os.path.splitext(os.path.basename(src))[0] + '.o')])
        if r.returncode != 0:
            shown(r.stdout + r.stderr)
            raise RuntimeError(f'{core}: {rel(src)} does not compile')
    shutil.copy(os.path.join(HERE, core + '.ld'), os.path.join(d, 'link.ld'))
    return d


def compile_flags(core, toolchain):
    """The tests' flags, which toolchain.cmake reads from CANON_RV_FLAGS:
    the core's, its defines, and with ubuntu picolibc's specs."""
    flags = (CORES[core]['flags'] + ' ' + CORES[core]['defines']).strip()
    return flags + ' ' + ' '.join(SPECS) if toolchain == 'ubuntu' else flags


def link_flags(sup):
    """The tests' link, which toolchain.cmake reads from CANON_RV_LINK:
    with ubuntu (sup None), picolibc's; with NCC, start.o, sys.o and
    link.ld, without the toolchain's start files, its C library and
    libgcc as its driver links them."""
    if sup is None:
        return list(LINK)
    return ['-nostartfiles', '-T', os.path.join(sup, 'link.ld'), os.path.join(sup, 'start.o'),
            os.path.join(sup, 'sys.o')]


def probe(core, out, sup):
    """Build and run a program that prints the core's facts and exits with
    PROBE_STATUS: QEMU must carry both, or no test's result means anything.
    Returns its line of output."""
    d = os.path.abspath(os.path.join(out, 'probe-' + core))
    os.makedirs(d, exist_ok=True)
    src, elf = os.path.join(d, 'probe.c'), os.path.join(d, 'probe')
    with open(src, 'w', encoding='utf-8') as f:
        f.write(PROBE)
    first = SPECS if sup is None else ['-DCANON_RV_MISA_FROM_START']
    r = sh([GCC, *CORES[core]['flags'].split(), *first, '-std=c99', '-O1', src,
            *link_flags(sup), '-o', elf])
    if r.returncode != 0:
        shown(r.stdout + r.stderr)
        raise RuntimeError(f'{core}: the probe does not build')
    got = run_test({'command': qemu(core) + [elf], 'cwd': d}, 60)
    lines = [line for line in got['tail'] if line.startswith('riscv probe:')]
    if got['outcome'] == 'times-out' or got['rc'] != PROBE_STATUS or not lines:
        shown('\n'.join(got['tail']))
        raise RuntimeError(f'{core}: under QEMU the probe exits with {got["rc"]}, not '
                           f'{PROBE_STATUS}, or prints no line: QEMU does not carry a '
                           f'program\'s output and exit status')
    want = f'__riscv_xlen {CORES[core]["xlen"]},'
    if want not in lines[0]:
        raise RuntimeError(f'{core}: the probe was not compiled for the core\'s width '
                           f'({want}): {lines[0]}')
    return lines[0]


def environment(core, toolchain, sup):
    env = dict(os.environ)
    env['CANON_RV_FLAGS'] = compile_flags(core, toolchain)
    env['CANON_RV_LINK'] = ' '.join(link_flags(sup))
    env['CANON_RV_QEMU'] = ';'.join(qemu(core))
    return env


def configure_and_build(core, build, out, env):
    b = os.path.abspath(os.path.join(out, f'{core}-{build}'))
    shutil.rmtree(b, ignore_errors=True)
    r = sh(['cmake', '-S', ROOT, '-B', b, '-G', 'Unix Makefiles',
            '-DCMAKE_TOOLCHAIN_FILE=' + os.path.join(HERE, 'toolchain.cmake'),
            '-DCMAKE_BUILD_TYPE=' + build], env=env)
    if r.returncode != 0:
        shown('\n'.join((r.stdout + r.stderr).splitlines()[-30:]))
        raise RuntimeError(f'{core} {build}: CMake does not configure')
    # -k: the tests that build are built, whatever does not.
    r = sh(['cmake', '--build', b, '--parallel', str(os.cpu_count() or 2), '--', '-k'], env=env)
    with open(b + '.build.log', 'w') as f:
        f.write(r.stdout + r.stderr)
    return b


def attributes(b, name, binary, core):
    """The binary's class, byte order, machine and float ABI (its ELF
    flags), its instruction set (Tag_RISCV_arch), and whether its test was
    compiled with the core's flags (CMake's flags.make); and their
    problems."""
    r = sh([READELF, '-h', '-A', binary])
    head = dict(re.findall(r'^\s*(Class|Data|Machine|Flags):\s*(.*?)\s*$', r.stdout, re.M))
    arch = (re.findall(r'^\s*Tag_RISCV_arch:\s*"?([^"\s]*)"?\s*$', r.stdout, re.M) or ['?'])[0]
    problems = []
    if head.get('Class') != CORES[core]['class'] or 'little endian' not in head.get('Data', '') \
            or head.get('Machine') != 'RISC-V' or 'soft-float ABI' not in head.get('Flags', ''):
        problems.append(f'it is {head.get("Class")}, {head.get("Data")}, {head.get("Machine")}, '
                        f'{head.get("Flags")}')
    if not arch.startswith(f'rv{CORES[core]["xlen"]}i'):
        problems.append(f'its Tag_RISCV_arch is {arch}')
    flags = os.path.join(b, 'CMakeFiles', name + '.dir', 'flags.make')
    text = open(flags, encoding='utf-8').read() if os.path.exists(flags) else ''
    if CORES[core]['flags'] not in text:
        problems.append(f'its flags.make has no {CORES[core]["flags"]}')
    return (f'{head.get("Class")}, {head.get("Data")}, {head.get("Machine")}, '
            f'{head.get("Flags")}; {arch}; compiled with {CORES[core]["flags"]}'), problems


def leg(toolchain, core, build, out, env, pins):
    """One build type: (notice line, differences, data), or raises."""
    t0 = time.time()
    b = configure_and_build(core, build, out, env)
    tests = cortexm.listed(b)
    if not tests:
        raise RuntimeError(f'{core} {build}: CTest lists no test')
    rows = []
    for t in tests:
        want = expected(pins, t['name'], toolchain, core, build)
        if os.path.exists(t['command'][-1]):
            got = run_test(t, PINNED_TIMEOUT if want[0] == 'times-out' else TIMEOUT)
        else:
            got = {'outcome': 'not-built', 'rc': None, 'fails': None, 'fail_lines': [],
                   'why': why_not_built(b, t['name'], env), 'seconds': None}
        rows.append({'name': t['name'], 'got': got, 'want': want})
    built = [t for t in tests if os.path.exists(t['command'][-1])]
    if not built:
        raise RuntimeError(f'{core} {build}: no test built')
    attrs, attr_problems = attributes(b, built[0]['name'], built[0]['command'][-1], core)
    if attr_problems:
        raise RuntimeError(f'{core} {build}: {built[0]["name"]} is not the {core}\'s: '
                           + '; '.join(attr_problems))
    names = {t['name'] for t in tests}
    diffs = []
    for r in rows:
        got = (r['got']['outcome'], r['got']['fails'])
        if got != r['want']:
            diffs.append(f'{r["name"]} (pinned {described(*r["want"])}, {described(*got)})')
    for p in pins:
        if p['test'] not in names:
            diffs.append(f'{p["test"]} (pinned at pins.txt:{p["line"]}, not a test)')
    passed = [r for r in rows if r['got']['outcome'] == 'passes']
    failed = [r for r in rows if r['got']['outcome'] in ('fails', 'times-out')]
    unbuilt = [r for r in rows if r['got']['outcome'] == 'not-built']
    minutes = (time.time() - t0) / 60
    line = (f'{TITLE} {core} {build}: {len(rows)} tests, {len(passed)} passed, '
            f'{len(failed)} failed')
    if failed:
        line += ' (' + ', '.join(f'{r["name"]} {described(r["got"]["outcome"], r["got"]["fails"])}'
                                 .replace(' fails ', ' ') for r in failed) + ')'
    line += f', {len(unbuilt)} not built'
    if unbuilt:
        line += ' (' + ', '.join(r['name'] for r in unbuilt) + ')'
    line += '; as pinned' if not diffs else (
        f'; {len(diffs)} difference(s): ' + ', '.join(diffs[:SHOWN])
        + (f', and {len(diffs) - SHOWN} more' if len(diffs) > SHOWN else ''))
    line += f'; {minutes:.1f} minutes'
    print(line)
    print(f'--- {core} {build}: {built[0]["name"]}: {attrs}')
    ran = sorted((r for r in rows if r['got']['seconds'] is not None),
                 key=lambda r: -r['got']['seconds'])
    print(f'--- {core} {build}: seconds: '
          + ', '.join(f'{r["name"]} {r["got"]["seconds"]}' for r in ran[:10]))
    for r in failed:
        g = r['got']
        print(f'--- {r["name"]}: {g["outcome"]}, exit {g["rc"]}, '
              f'{len(g["fail_lines"])} FAIL line(s) ---')
        shown('\n'.join(g['fail_lines'][:25] + (['...'] if len(g['fail_lines']) > 25 else [])
                        + ['(the last other lines)'] + g['tail']))
    reasons = {}
    for r in unbuilt:
        reasons.setdefault(r['got']['why'][0], []).append(r['name'])
    for why, which in sorted(reasons.items(), key=lambda kv: -len(kv[1])):
        print(f'--- not built ({len(which)}): {", ".join(which)}')
        shown(why)
    if diffs:
        print(f'--- {core} {build}: differences from the pins ({len(diffs)}) ---')
        shown('\n'.join(diffs))
    data = {'toolchain': toolchain, 'core': core, 'build': build,
            'minutes': round(minutes, 1),
            'tests': len(rows), 'passed': [r['name'] for r in passed],
            'failed': {r['name']: described(r['got']['outcome'], r['got']['fails'])
                       for r in failed},
            'seconds': {r['name']: r['got']['seconds'] for r in rows
                        if r['got']['seconds'] is not None},
            'not_built': {r['name']: r['got']['why'] for r in unbuilt},
            'differences': diffs, 'attributes': attrs, 'line': line}
    with open(b + '.json', 'w') as f:
        json.dump(data, f, indent=1)
    return line, diffs, data


def check():
    pins, problems = read_pins()
    tests = set(cortexm.cmake_tests())
    for p in pins:
        if p['test'] not in tests:
            problems.append(f'pins.txt:{p["line"]}: {p["test"]} is not a test of CMakeLists.txt')
    for toolchain in TOOLCHAINS:
        for core in CORES:
            for build in BUILDS:
                for t in sorted({p['test'] for p in pins}):
                    m = matching(pins, t, toolchain, core, build)
                    if len(m) > 1:
                        problems.append(f'pins.txt:{m[0]["line"]},{m[1]["line"]}: {t} pinned '
                                        f'twice for {toolchain} {core} {build}')
    for f in SUPPORT:
        if not os.path.exists(os.path.join(HERE, f)):
            problems.append(f'tools/riscv/{f}: no such file')
    for p in problems:
        print('  ' + p)
    print(f'riscv check: {len(pins)} pins, {len(tests)} tests in CMakeLists.txt; '
          f'{len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    if argv[:1] == ['check'] and len(argv) == 1:
        return check()
    args, toolchain, report_only = [], 'ubuntu', False
    rest = list(argv)
    while rest:
        a = rest.pop(0)
        if a == '--toolchain' and rest:
            toolchain = rest.pop(0)
        elif a == '--report-only':
            report_only = True
        else:
            args.append(a)
    if len(args) < 2 or args[0] != 'run' or args[1] not in CORES \
            or toolchain not in TOOLCHAINS or any(b not in BUILDS for b in args[2:]):
        print(__doc__)
        return 2
    core, builds = args[1], args[2:] or list(BUILDS)
    first = versions(core, toolchain)
    for v in first:
        print(v)
    print(f'C library and core: {facts(core, toolchain)}')
    print(f'Toolchain: {toolchain}; core: {core}; flags: {CORES[core]["flags"]} '
          f'{CORES[core]["defines"]}'.rstrip())
    if toolchain != 'ubuntu':
        print('Start and system calls: tools/riscv/start.S and sys.c, linked with '
              f'tools/riscv/{core}.ld' + (', supervisor mode, from 0x40000000 by Sv39'
                                           if core == 'rv64' else ', machine mode'))
    print('QEMU: ' + ' '.join(qemu(core)))
    pins, problems = read_pins()
    os.makedirs(OUT, exist_ok=True)
    all_diffs = list(problems)
    try:
        for name in (GCC, CORES[core]['qemu'], READELF, 'bash') \
                + ((OBJDUMP,) if toolchain != 'ubuntu' else ()):
            if not shutil.which(name):
                raise RuntimeError(f'{name} must be on the PATH')
        if TOOLCHAINS[toolchain] not in first[0]:
            raise RuntimeError(f'{GCC} is not {toolchain}\'s, whose --version says '
                               f'"{TOOLCHAINS[toolchain]}": {first[0]}')
        sup = support(core, OUT, toolchain)
        line = probe(core, OUT, sup)
        print(line)
        print(f'::notice title={TITLE} {core} probe::{line}')
        env = environment(core, toolchain, sup)
        for build in builds:
            line, diffs, _ = leg(toolchain, core, build, OUT, env, pins)
            print(f'::notice title={TITLE} {core} {build}::{line}')
            all_diffs += diffs
    except RuntimeError as e:
        print(f'::error title={TITLE} {core}::{e}')
        return 1
    if all_diffs and ENFORCE and not report_only:
        print(f'::error title={TITLE} {core}::{len(all_diffs)} difference(s) from '
              f'tools/riscv/pins.txt')
        return 1
    if all_diffs:
        print(f'REPORT-ONLY: {len(all_diffs)} difference(s) from the pins, not failing '
              f'({"--report-only" if report_only else "ENFORCE is off"})')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
