#!/usr/bin/env python3
"""tools/lemmas.py check  (run from the repository root)

Each lemma is proved by a job. WP takes a lemma that a file states as known in
every goal of that file, and proves the lemma itself only where it is asked to: a
run on a whole file asks for each lemma that the file reads; a run on functions
by name (-wp-fct) asks for none; and -wp-prop asks for those it names, or for all
with @lemma. So a lemma in a file that only the second kind reads would be taken
and never proved.

Until VERIFY-436 a step of 7 · Proofs: -CC asked this of the files beside the
drivers, and followed no #include further than one file. This follows them all,
and asks it of the library's headers too.

Prints how many lemmas there are and which kind of job proves them; exits 1 on
one that no job proves, and on a name that -wp-prop gives and no file states.
"""
import importlib.util
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
PLACES = ('core', 'semantics', 'data', 'algo', 'util', 'vmacros/vdrivers')
LEMMA = re.compile(r'\b(?:check |admit )?lemma\s+(\w+)\s*(?:\{[^}]*\}\s*)?:')
FOLDERS = ('', 'core/primitives', 'core', 'semantics', 'data', 'algo', 'util')


def script(path):
    spec = importlib.util.spec_from_file_location(os.path.basename(path)[:-3], os.path.join(ROOT, path))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def read(path):
    with open(os.path.join(ROOT, path), encoding='utf-8') as fh:
        return fh.read()


def reads(path, seen=None):
    """The repository's files that this one brings with it, itself among them."""
    seen = set() if seen is None else seen
    if path in seen:
        return seen
    seen.add(path)
    for name in re.findall(r'^\s*#\s*include\s+"([^"]+)"', read(path), re.M):
        for folder in (os.path.dirname(path), *FOLDERS):
            found = os.path.normpath(os.path.join(folder, name))
            if os.path.isfile(os.path.join(ROOT, found)):
                reads(found, seen)
                break
    return seen


def main(argv):
    if argv[1:] != ['check']:
        print(__doc__)
        return 2
    stated = {}
    for place in PLACES:
        for folder, _, names in os.walk(os.path.join(ROOT, place)):
            for name in names:
                if name.endswith('.h'):
                    path = os.path.relpath(os.path.join(folder, name), ROOT)
                    for lemma in LEMMA.findall(read(path)):
                        stated.setdefault(lemma, set()).add(path)
    proved, problems = {}, []
    for unit, (path, _, _) in script('tools/agreement/agreement.py').UNITS.items():
        files = reads(path)
        for lemma, where in stated.items():
            if where & files:
                proved.setdefault(lemma, set()).add(unit)
    for row in script('tools/machdeps/families.py').rows():
        asked = [x for x in row.get('prop', '').split(',') if x]
        if not asked and 'fct' in row:
            continue
        files = reads('vmacros/vdrivers/' + row['driver'])
        here = {lemma for lemma, where in stated.items() if where & files}
        for name in asked:
            if not name.startswith(('@', '-', '+')) and name not in here:
                problems.append(f"family {row['family']} asks for {name}, which none of its files states")
        for lemma in here:
            if not asked or '@lemma' in asked or lemma in asked:
                proved.setdefault(lemma, set()).add('family ' + row['family'])
    for lemma in sorted(set(stated) - set(proved)):
        problems.append(f"{', '.join(sorted(stated[lemma]))} states the lemma {lemma}, which no job proves")
    for problem in problems:
        print(f'::error title=lemmas::{problem}')
    units = sum(1 for who in proved.values() if any(not w.startswith('family ') for w in who))
    print(f'lemmas: {len(stated)} in {len(set().union(*stated.values()))} files; {units} proved in a unit of 4 to 6, '
          f'{len(proved) - units} in a family of 7 alone; {len(problems)} problem(s)')
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
