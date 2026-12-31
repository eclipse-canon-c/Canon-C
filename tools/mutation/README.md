# Mutation tests: would the tests notice?

Coverage says that a test goes through a line, and MC/DC that each condition
was taken both ways. Neither says that a test would fail if the line were
wrong. `mutation.py` asks that of every header with code: it makes one small
wrong change, builds the header's own tests with it, runs them, and writes
down whether one fails.

- **The changes**: `<` for `<=`, `+` for `-`, `&&` for `||` and the like; a 0
  for a 1, `true` for `false`; a condition that always holds, or never; a `!`,
  a `break` or a `continue` gone; a call or an assignment gone. A contract's
  own call is not left out: `tools/contract_tests.py` has a test for each.
- **The builds**, one after another until a test fails in one: TinyCC's, the
  same with the lifetimes' checks and without the contracts, GCC's with the
  address and undefined-behaviour sanitizers, and that on the portable code of
  `bits.h`, `checked.h` and `saturating.h`.
- **`left.txt`** has the changes that no test notices, header by header, and
  above them why each makes no difference, or none that can be asked here.

A run fails for a change that no test notices and `left.txt` does not have: a
question that no test asks. The answer is a test, or, if the change makes no
difference, a line there with the reason. It fails too for a line there that a
test notices now, or that the header no longer has.

```sh
python3 tools/mutation/mutation.py run                    # every header, half an hour on two cores
python3 tools/mutation/mutation.py run data/bitset.h      # one, some seconds
python3 tools/mutation/mutation.py run --write data/bitset.h
python3 tools/mutation/mutation.py list data/bitset.h     # the changes, and nothing done
```

It needs `tcc` and `gcc`, and changes nothing in the checkout: it works in
copies. `--write` writes what is left into `left.txt`; the reasons stay as they
are, and each new line needs one.

`23 · Mutation tests` (`.github/workflows/mutation.yml`) runs it by hand, before
a release (`RELEASES.md`), and when its own files change. It is no check of
every push: the author's choice of 2026-12-31.

**What it found.** VERIFY-403 asked first, from outside the repository, and
wrote tests for what nobody had asked: the message of a broken contract, the
greatest number of a random range, a text longer than its arena. VERIFY-419 added
the calls and assignments left out one at a time, 1,096 of them, and read what was
left place by place. It wrote tests for more: the bits past the end of a set in an
exclusive or, a deque cleared where its next free place is not the buffer's first,
the first capacity of a dynamic vector, a message of one character, a vector of
one item, the `'\0'` behind a text in memory that was used before, the null pointer
that each checked function refuses. The library was right in each.

**Read each line that is left**, and at its place: the same words stand in several
functions, and a reason that is true of one is not true of the next. VERIFY-403
had read them by their words alone, and passed over fifteen that a program can see.
