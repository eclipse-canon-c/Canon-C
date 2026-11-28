#!/usr/bin/env python3
"""header_names.py: no header of the library has the name of a C library
header, a POSIX one, or a common platform's (VERIFY-143).

A header found by its bare name, under -I for its directory, shadows the
system header of that name, since -I is searched before the system's
directories: core/primitives/limits.h shadowed <limits.h> (VERIFY-140
split it and removed it), and util/time.h shadowed <time.h> under -I util
(VERIFY-110; VERIFY-143 renamed it util/stopwatch.h).

The check reads every .h under the library's directories, DIRS, and fails
on one whose name, in any case, is one of NAMES and is not in KNOWN; and
on an entry of KNOWN that no longer clashes, its header renamed or gone.
So KNOWN only shrinks: a header renamed, its entry is removed, as the
check then requires. Adding one is a decision, to be recorded in
docs/deviations.md.

Usage: python3 tools/header_names.py
"""
import os
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
DIRS = ('core', 'semantics', 'data', 'algo', 'util', 'integrations')

# The C library's headers, C89 to C23.
C = """assert complex ctype errno fenv float inttypes iso646 limits locale math
setjmp signal stdalign stdarg stdatomic stdbit stdbool stdckdint stddef
stdint stdio stdlib stdnoreturn string tgmath threads time uchar wchar
wctype"""
# POSIX.1-2017's that have a bare name (those under sys/, arpa/, net/ and
# netinet/ are found by their directory's name too).
POSIX = """aio cpio dirent dlfcn fcntl fmtmsg fnmatch ftw glob grp iconv langinfo
libgen monetary mqueue ndbm netdb nl_types poll pthread pwd regex sched
search semaphore spawn strings stropts syslog tar termios trace ulimit
unistd utime utmpx wordexp"""
# Common platforms' own: glibc's, the BSDs', MSVC's and Windows'.
COMMON = """alloca conio direct endian err error features getopt io malloc memory
paths process sysexits values windows"""

NAMES = {}
for kind, names in (('the C library', C), ('POSIX', POSIX), ('a common platform', COMMON)):
    for n in names.split():
        NAMES[n + '.h'] = kind

# Known clashes, each with the header it clashes with. The list only shrinks.
KNOWN = {
    'algo/search/search.h': "POSIX's <search.h>",
    'core/memory.h': "<memory.h> of glibc, the BSDs and MSVC",
    'semantics/error.h': "glibc's <error.h>",
}


def headers():
    for d in DIRS:
        for top, dirs, files in os.walk(os.path.join(ROOT, d)):
            dirs.sort()
            for f in sorted(files):
                if f.endswith('.h'):
                    yield os.path.relpath(os.path.join(top, f), ROOT).replace(os.sep, '/')


def main():
    found, problems = [], []
    count = 0
    for rel in headers():
        count += 1
        name = os.path.basename(rel).lower()
        if name in NAMES:
            found.append(rel)
            if rel not in KNOWN:
                problems.append(f'{rel}: the name of {NAMES[name]}\'s <{name}>, '
                                f'and not in KNOWN')
    for rel, what in sorted(KNOWN.items()):
        if rel not in found:
            problems.append(f'{rel}: in KNOWN ({what}), but no header of that name clashes: '
                            f'remove its entry')
    for p in problems:
        print(f'PROBLEM: {p}')
    print(f'header names: {count} headers under {", ".join(DIRS)}; '
          f'{len(found)} known clash(es): {", ".join(found) or "none"}; '
          f'{len(problems)} problem(s)')
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
