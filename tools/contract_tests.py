#!/usr/bin/env python3
"""contract_tests.py: every contract of the library fires in a test, by its
own message (VERIFY-386).

A contract that has lost its check fails no test that only uses the library
as it should. So each require_msg() and ensure_msg() of the headers, DIRS, has
a test that breaks it and names its message, through test/support/fires.h's
EXPECT_FIRES and EXPECT_ENSURES, which pass only if that contract fails and
no other.

This check reads both and runs nothing: each message of the headers must be
the message of such a call in a test. Part of a message can be a macro's
parameter, "slice_" #type "_from: ...": then a call must name a message that
has a word in that place, and as many different ones as contracts have the
same text. A message that is a parameter alone, the caller's own, is counted
and asks for no more than one call. Whether the calls pass, the tests' runs
say.

Usage: python3 tools/contract_tests.py [list]
"list" prints each contract with the calls that name it.
"""
import collections
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
DIRS = ('core', 'semantics', 'data', 'algo', 'util')
ASKS = ('require_msg', 'ensure_msg')
FIRES = ('EXPECT_FIRES', 'EXPECT_ENSURES', 'FIRES_RUN_')
# contract.h defines them, fires.h the calls: neither uses them for itself
NOT_THESE = ('core/primitives/contract.h', 'test/support/fires.h')

STRING = r'"(?:[^"\\\n]|\\.)*"'
WORD = '\x00'          # a macro's parameter in a message


def files(tops, ends):
    for d in tops:
        for top, dirs, names in os.walk(os.path.join(ROOT, d)):
            dirs.sort()
            for f in sorted(names):
                p = os.path.relpath(os.path.join(top, f), ROOT).replace(os.sep, '/')
                if f.endswith(ends) and p not in NOT_THESE:
                    yield p


def text(path):
    """The file without its comments, each line where it was."""
    with open(os.path.join(ROOT, path), encoding='utf-8') as f:
        s = f.read()
    keep = re.compile(STRING + r"|'(?:[^'\\\n]|\\.)+'|/\*.*?\*/|//[^\n]*", re.S)
    s = keep.sub(lambda m: m.group(0) if m.group(0)[0] in '"\'' else
                 re.sub(r'[^\n]', ' ', m.group(0)), s)
    return s.replace('\\\n', ' \n')


def calls(s, names):
    """(line, name, [arguments]) of each call of a macro of names, its own
    #define left out."""
    for m in re.finditer(r'\b(' + '|'.join(names) + r')\s*\(', s):
        line = s[s.rfind('\n', 0, m.start()) + 1:m.start()]
        if re.match(r'\s*#\s*define\s*$', line):
            continue
        args, depth, at, k = [], 0, m.end(), m.end()
        while True:
            t = re.compile(STRING + r"|'(?:[^'\\\n]|\\.)+'").match(s, k)
            if t:
                k = t.end()
                continue
            c = s[k]
            if c in '([{':
                depth += 1
            elif c in ')]}':
                if depth == 0:
                    args.append(s[at:k])
                    break
                depth -= 1
            elif c == ',' and depth == 0:
                args.append(s[at:k])
                at = k + 1
            k += 1
        yield s.count('\n', 0, m.start()) + 1, m.group(1), args


def message(arg):
    """The message an argument gives: its strings joined, WORD for each part
    that is not one; None where it has no string at all."""
    out = []
    for t in re.finditer(STRING + r'|#\s*\w+|\w+\s*\([^()]*\)|\w+', arg):
        out.append(t.group(0)[1:-1] if t.group(0)[0] == '"' else WORD)
    if not any(o != WORD for o in out):
        return None
    return ''.join(out)


def main():
    listing = sys.argv[1:] == ['list']
    if sys.argv[1:] and not listing:
        sys.exit(__doc__)
    named = collections.defaultdict(list)            # a test's message: where
    for p in files(('test',), ('.c', '.cpp')):
        for line, _, args in calls(text(p), FIRES):
            said = message(args[-1])
            if said is not None and WORD not in said:
                named[said].append('%s:%d' % (p, line))
    asked = collections.OrderedDict()                # a contract's message: where
    theirs = 0
    headers = 0
    for p in files(DIRS, ('.h',)):
        n = 0
        for line, _, args in calls(text(p), ASKS):
            n += 1
            said = message(args[-1])
            if said is None:
                theirs += 1
                if listing:
                    print('%s:%d: the caller\'s own message' % (p, line))
            else:
                asked.setdefault(said, []).append('%s:%d' % (p, line))
        headers += n > 0
    bad = 0
    for said, places in asked.items():
        want = re.compile(r'\w+'.join(re.escape(x) for x in said.split(WORD)))
        have = [t for t in named if want.fullmatch(t)]
        if listing:
            print('%s: "%s": %s' % (', '.join(places), said.replace(WORD, '...'),
                                    '; '.join(w for t in have for w in named[t]) or 'no test'))
        if len(have) < len(places):
            bad += 1
            print('::error title=contract tests::%s: "%s": %d contract(s), %d message(s) named by a test'
                  % (', '.join(places), said.replace(WORD, '...'), len(places), len(have)))
    total = sum(len(v) for v in asked.values()) + theirs
    print('contract tests: %d contracts in %d headers, each with a test that names its message '
          '(%d give the caller\'s own): %d problem(s)' % (total, headers, theirs, bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
