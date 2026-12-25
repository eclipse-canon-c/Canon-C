#!/usr/bin/env python3
"""tools/machdeps/line.py MODEL.yaml...

Each Frama-C machine model in a line, printed and as a notice (VERIFY-359):
the sizes and alignments the proofs rest on, the types the library's own
name, the byte order and whether plain char is signed.
"""
import os
import sys

import yaml


def line(path):
    with open(path, encoding='utf-8') as f:
        m = yaml.safe_load(f)
    size = ', '.join(f'{t} {m.get("sizeof_" + t)}'
                     for t in ('short', 'int', 'long', 'longlong', 'ptr', 'float', 'double', 'longdouble'))
    align = ', '.join(f'{t} {m.get("alignof_" + t)}' for t in ('int', 'longlong', 'ptr', 'double'))
    types = ', '.join(f'{t} {m.get(t)}' for t in ('size_t', 'ptrdiff_t', 'uintptr_t', 'wchar_t'))
    return (f'sizes: {size}; alignments: {align}; {types}; '
            f'{"little" if m.get("little_endian") else "big"}-endian, plain char '
            f'{"unsigned" if m.get("char_is_unsigned") else "signed"}; {len(m)} fields, '
            f'{len(m.get("custom_defs") or {})} macros')


def main(paths):
    for p in paths:
        name = os.path.basename(p)[len('machdep_'):-len('.yaml')]
        if not os.path.exists(p):
            print(f'::notice title=machine model {name}::not generated')
            continue
        print(f'::notice title=machine model {name}::{line(p)}')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
