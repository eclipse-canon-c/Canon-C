#!/usr/bin/env python3
"""prelude.py TARGET ASM-DIR: each function's prelude in the AArch64
assembly ccomp wrote, one file per test source (VERIFY-149).

CompCert 3.18's AArch64 prelude (aarch64/Asmexpand.ml, Pallocframe) lowers
the stack pointer in two steps, by the frame's size less its back link's
offset, then by that offset, and stores the back link and the return
address, `stp x15, x30`, between them. Where the offset is 8 mod 16 the
stack pointer is too, between the two: CompCert's issue #614, fixed on its
master by #617 (2026-11-24), in no release. AArch64 faults on a load or
store whose base is the stack pointer when that is not 16-aligned. So for
each function, from its label to its `stp x15, x30`: the `sub sp, sp`
before the store, summed; the store's base is the stack pointer lowered by
that sum, and a pre-indexed store lowers it further.

  storing:     the store's base not 16-aligned, the frame larger than 512
               bytes: AArch64 faults on the store itself;
  between:     the base 16-aligned, the stack pointer after the pre-indexed
               store not: no load or store through it until the next `sub`.

Prints each function storing through an unaligned stack pointer, and a
notice: how many functions store so, in which tests, how many leave the
stack pointer unaligned between two instructions, of how many functions.
Fails nothing: it reports.
"""
import os
import re
import sys

LOCAL = re.compile(r'^\.?L\d+$')                # .L12 (ELF), L12 (Darwin)
LABEL = re.compile(r'^([A-Za-z_$.][\w$.]*):\s*$')
SUB_IMM = re.compile(r'^\s*sub\s+sp,\s*sp,\s*#(\d+)\s*$')
SUB_X16 = re.compile(r'^\s*sub\s+sp,\s*sp,\s*x16\b')
MOVZ = re.compile(r'^\s*movz\s+x16,\s*#(\d+)(?:,\s*lsl\s*#(\d+))?\s*$')
MOVK = re.compile(r'^\s*movk\s+x16,\s*#(\d+)(?:,\s*lsl\s*#(\d+))?\s*$')
STP = re.compile(r'^\s*stp\s+x15,\s*x30,\s*\[sp(?:,\s*#(-?\d+))?\](!?)\s*$')
INSN = re.compile(r'^\s+[a-z]')                 # an instruction or a directive


def functions(path):
    """Yields (name, lines) for each label's code, local labels kept in."""
    name, body = None, []
    with open(path, encoding='utf-8', errors='replace') as f:
        for line in f:
            m = LABEL.match(line)
            if m and not LOCAL.match(m.group(1)):
                if name is not None:
                    yield name, body
                name, body = m.group(1), []
            elif name is not None:
                body.append(line.rstrip('\n'))
    if name is not None:
        yield name, body


def prelude(body):
    """(kind, lowered, stored-at) of a body's prelude, or None if it has none."""
    lowered, x16 = 0, 0
    for line in body:
        m = SUB_IMM.match(line)
        if m:
            lowered += int(m.group(1))
            continue
        m = MOVZ.match(line)
        if m:
            x16 = int(m.group(1)) << int(m.group(2) or 0)
            continue
        m = MOVK.match(line)
        if m:
            shift = int(m.group(2) or 0)
            x16 = (x16 & ~(0xFFFF << shift)) | (int(m.group(1)) << shift)
            continue
        if SUB_X16.match(line):
            lowered += x16
            continue
        m = STP.match(line)
        if m:
            off = int(m.group(1) or 0)
            if lowered % 16:
                return 'storing', lowered, off
            if m.group(2) and (lowered - off) % 16:
                return 'between', lowered, off
            return 'aligned', lowered, off
    return None


def main():
    target, folder = sys.argv[1], sys.argv[2]
    strip = target.endswith('macos')            # Darwin's symbols: _name
    if not os.path.isdir(folder):
        print(f'::notice title=compcert {target} preludes::no assembly in {folder}')
        return 0
    total, storing, between, none = 0, {}, {}, 0
    for f in sorted(os.listdir(folder)):
        if not f.endswith('.s'):
            continue
        test = f[:-2]
        if test.endswith('_defs'):
            test = test[:-len('_defs')] + '_test'
        for name, body in functions(os.path.join(folder, f)):
            if not any(INSN.match(l) and not l.strip().startswith('.') for l in body):
                continue                        # data, not code
            total += 1
            p = prelude(body)
            if p is None:
                none += 1
                continue
            kind, lowered, off = p
            fn = name[1:] if strip and name.startswith('_') else name
            if kind == 'storing':
                storing.setdefault(test, []).append(fn)
                print(f'{test}: {fn}: stp x15, x30 through sp lowered by {lowered}'
                      f' ({lowered % 16} mod 16)')
            elif kind == 'between':
                between.setdefault(test, []).append(fn)
    n_st = sum(len(v) for v in storing.values())
    n_bt = sum(len(v) for v in between.values())
    where = '; '.join(f'{t} ({" ".join(fs)})' for t, fs in sorted(storing.items()))
    line = (f'{n_st} of {total} functions store through a stack pointer not '
            f'16-aligned, in {len(storing)} test(s)' + (f': {where}' if where else '')
            + f'; {n_bt} leave it unaligned between two instructions, in '
            f'{len(between)} test(s)')
    if none:
        line += f'; no prelude found: {none}'
    print(f'::notice title=compcert {target} preludes::{line}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
