#!/usr/bin/env python3
"""
repro.py -- VERIFY-254's reproducers under a CPAchecker, report-only.

Each program of this folder, its entry function main, under the two
configurations cpachecker.py runs a harness under: CPAchecker's default
configuration and specification, the claims check, and its own
signed-overflow analysis, --predicateAnalysis--overflow; with its
launcher, Java and options, 60 s of CPU a run. In tools/cbmc/, each
defect stopped both.

    atomic_init.c       a local initialized by GCC's __atomic_fetch_add, as
                        lifetime.h's counter at its atomic levels: 4.3 stops
                        building its model of the program, a
                        ClassCastException (VERIFY-241's F8)
    null_conditional.c  a function pointer initialized by a conditional whose
                        last operand is a null pointer constant, as
                        tools/cbmc/ownership.c had it: 4.3 does not parse it
                        (VERIFY-242)
    hook_conditional.c  a function's result chosen by a conditional between a
                        null pointer cast to its type and two functions, as
                        tools/cbmc/region.c had it: 4.3 threw
                        java.lang.UnsupportedOperationException (VERIFY-242,
                        VERIFY-243)

Each is C that gcc and Clang take, and nothing in it can fail, neither a
claim nor a signed operation: a CPAchecker that reads it answers TRUE in
both. Each run's verdict, or the line that says why it gave none, is a
notice; the CPAchecker and its Java are another. Nothing fails but a run
that cannot start.

    python3 tools/probes/verify-254/repro.py --tool DIR LABEL

DIR is where a CPAchecker is unpacked, as cpachecker.py's --tool, LABEL
what the notices call it. Run from the repository's root: each run's
output is in cpachecker_out/probe-LABEL-NAME/, or
probe-LABEL-NAME-overflow/.
"""
import os
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'cpachecker'))
import cpachecker  # noqa: E402

PROGRAMS = ['atomic_init.c', 'null_conditional.c', 'hook_conditional.c']
# The claims check, and the signed-overflow check: its name in the notices,
# and its options.
CONFIGS = [('', ()), (' overflow', tuple(cpachecker.OVERFLOW))]
LIMIT = '60s'


def data(text):
    """A workflow command's message, escaped."""
    return text.replace('%', '%25').replace('\r', '%0D').replace('\n', '%0A')


def main(argv):
    if len(argv) != 4 or argv[1] != '--tool':
        print(__doc__)
        return 2
    tool_dir, label = argv[2], argv[3]
    tool = cpachecker.launcher(tool_dir)
    env, java, java_from = cpachecker.java_env()
    lines = cpachecker.output_lines([tool, '--version', '--heap', cpachecker.HEAP], env)
    version = cpachecker.version_line(lines)
    jvm = cpachecker.output_lines([java, '-version'], env)[0]
    print(f'{label}: {version}; Java: {jvm} ({java_from})', flush=True)
    print(f'::notice title=cpachecker probe {label} tool::{data(version)}; Java: {data(jvm)} ({java_from})',
          flush=True)
    for name in PROGRAMS:
        stem = os.path.splitext(name)[0]
        for check, config in CONFIGS:
            run = f'probe-{label}-{stem}' + check.replace(' ', '-')
            workdir = os.path.abspath(os.path.join(cpachecker.OUT, run))
            verdict, line, seconds, cpu, _ = cpachecker.run_one(tool, os.path.join(HERE, name), workdir,
                                                                'main', env, LIMIT, config)
            said = line if verdict else f'no verdict: {line}'
            text = f'{said[:cpachecker.SHOWN]}; {seconds} s, {cpu} s of CPU'
            print(f'{label} {name}{check}: {text}', flush=True)
            print(f'::notice title=cpachecker probe {label} {stem}{check}::{data(text)}', flush=True)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
