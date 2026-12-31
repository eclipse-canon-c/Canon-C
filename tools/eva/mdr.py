#!/usr/bin/env python3
"""
mdr.py -- MdR's SARIF of 14 · Eva's runs, for GitHub's code scanning
(VERIFY-082).

MdR, Frama-C's Markdown Report plug-in, writes the property statuses of an
analysis as SARIF. tools/eva/eva.py has it write one file for each program
at each machine model, from the run its pins compare
(eva_out/MODEL/PROGRAM.sarif, with -mdr-no-print-libc: none of Frama-C's
libc's own properties). An alarm is a result under the alarm's name as
rule, its status as the kind (open for Unknown, fail for Invalid). Any
other property is a result under the rule user-spec of the kind pass,
whatever its status, and of the level none unless it is invalid: Frama-C
29's MdR does not give it its kind (VERIFY-082's run 1: of 293540
results, the 30 alarms open and the others pass, none open at any of the
pins' 744 preconditions and assertions).

merge writes the properties that Eva leaves open, every one to eva_open.sarif,
which the run keeps, and to OUT, for code scanning, those that no pin holds:
new ones, which tools/eva/README.md ("Pins") does not explain yet. Until
VERIFY-418 code scanning had them all, and showed as a security concern what the
repository says why it holds. The properties are:

- an alarm, as MdR's open result at its file and line under its name: MdR
  and Report's table must agree on it;
- an open assertion, or a call whose precondition Eva leaves open, as
  Report's table, from which the pins are made, gives it: its file, line
  and status, at the region of MdR's result there (the line's, when MdR
  has none with columns). MdR's result for it would say pass.

Every result has a start line and two columns, as GitHub's smallest
example: in VERIFY-082's run 2, of 84 results uploaded, the 81 with only a
start line made no alert.

A pin holds a property if the pinned block of its program at its model has its
line, as eva.py prints it (eva.py, pin_block). The same property at another
model, or on another line, is not held.

One property at several models or programs is one result, which names
them. Each result is at level warning for Unknown, error for Invalid, and
of SARIF's default kind, fail: MdR gives an Unknown status the level none,
and code scanning does not show a result of level none.

Each result carries its own fingerprint, from its rule, its file, the text
of its line and the property. Code scanning tells alerts apart by the
fingerprint. The upload computes one from the line alone, which would make
two properties on one line one alert; finding ours, it keeps ours, with a
warning for each (VERIFY-082's run 1: the two alarms of ptr.c's line 38
two alerts). It does not change when the line moves, nor when the models
or the programs do.

MdR's other open results are counted, not uploaded.

    python3 tools/eva/mdr.py merge [DIR] [OUT]
        DIR (default eva_out): eva.py run's output, a directory per model.
        OUT (default eva.sarif): one SARIF run for code scanning, with the
        properties that no pin holds, so with none while the pins hold;
        and eva_open.sarif next to it, one with all of them. Both are written
        only when every program has its SARIF at every model. Prints each
        result; the notices go to notices_mdr.txt.

A program with no SARIF at a model, or a pinned alarm with no open result
in MdR's SARIF, is a problem, which fails the job (ENFORCE, since
VERIFY-082's run 3; runs 1 and 2 reported): eva.sarif is then not
uploaded. MdR's results of level error, which it gives an invalid
property, are counted and listed by place, not uploaded.
"""
import collections
import glob
import hashlib
import json
import os
import sys
from urllib.parse import unquote

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import eva  # noqa: E402  (the programs, the models and the summaries)

ENFORCE = True    # since VERIFY-082's run 3; runs 1 and 2 reported

# SARIF's kinds for a status Eva leaves open: Unknown, Invalid, Inconsistent.
OPEN_KINDS = ('open', 'fail', 'review')
NOTICES = 'notices_mdr.txt'
ALL = 'eva_open.sarif'    # every open property, pinned or not (VERIFY-418)
CUT = 4000        # the runner cuts an annotation at 4096 characters


def load(path):
    with open(path, encoding='utf-8') as f:
        return json.load(f)


def where(art):
    """The repository file an artifactLocation names, or None. Frama-C
    writes a file under its current directory, the repository's root, as
    relative to PWD, and its own files (libc) as relative to FRAMAC_SHARE."""
    uri = unquote(art.get('uri') or '')
    base = art.get('uriBaseId')
    if base and base != 'PWD':
        return None
    if uri.startswith('file://'):
        uri = uri[len('file://'):]
    if os.path.isabs(uri):
        uri = os.path.relpath(uri, ROOT)
    path = os.path.normpath(uri)
    if path.startswith('..') or not os.path.isfile(os.path.join(ROOT, path)):
        return None
    return path


def region(reg):
    """The region's lines and columns, those SARIF allows (1 and up), an
    end before its start left out."""
    out = {k: reg[k] for k in ('startLine', 'startColumn', 'endLine', 'endColumn')
           if isinstance(reg.get(k), int) and reg[k] >= 1}
    if out.get('endLine', out.get('startLine', 0)) < out.get('startLine', 0):
        out.pop('endLine')
        out.pop('endColumn', None)
    if ('endColumn' in out and out.get('endLine', out.get('startLine')) == out.get('startLine')
            and out['endColumn'] <= out.get('startColumn', 1)):
        out.pop('endColumn')
    return out


def results_of(doc):
    """MdR's results, its rules' descriptions and its tool's driver."""
    results, rules, driver = [], {}, {}
    for run in doc.get('runs') or []:
        tool = (run.get('tool') or {}).get('driver') or {}
        driver = driver or tool
        for comp in [tool] + list(run.get('taxonomies') or []) + [run.get('resources') or {}]:
            for r in list(comp.get('rules') or []) + list(comp.get('taxa') or []):
                if isinstance(r, dict) and r.get('id'):
                    rules.setdefault(r['id'], ((r.get('shortDescription') or {}).get('text') or '').strip())
        results.extend(run.get('results') or [])
    return results, rules, driver


def place(res):
    """A result's file, line and region, or None outside the repository."""
    locs = res.get('locations') or []
    if not locs:
        return None
    phys = locs[0].get('physicalLocation') or {}
    path = where(phys.get('artifactLocation') or {})
    reg = phys.get('region') or {}
    line = reg.get('startLine')
    if path is None or not isinstance(line, int) or line < 1:
        return None
    return path, line, region(reg)


def rule_of(item):
    """The rule of MdR's result for a property a pin holds: the alarm's name
    for an alarm, user-spec for a user annotation or a precondition."""
    if item['class'] == 'alarm' and not item['kind'].startswith('user '):
        return item['kind']
    return 'user-spec'


def file_lines(path, cache={}):
    if path not in cache:
        with open(os.path.join(ROOT, path), encoding='utf-8', errors='replace') as f:
            cache[path] = f.read().split('\n')
    return cache[path]


def source_line(path, line):
    """The text of a file's line, its spaces collapsed."""
    lines = file_lines(path)
    return ' '.join(lines[line - 1].split()) if 0 < line <= len(lines) else ''


def complete(reg):
    """Whether a region has the start line and the two columns GitHub's
    smallest example has: a result without them does not become an alert
    (VERIFY-082's run 2: 84 uploaded, the 3 with them alerts)."""
    return all(k in reg for k in ('startLine', 'startColumn', 'endColumn'))


def line_region(path, line):
    """A line's text, from its first character to its last, as a region."""
    lines = file_lines(path)
    text = lines[line - 1].rstrip() if 0 < line <= len(lines) else ''
    first = len(text) - len(text.lstrip())
    return {'startLine': line, 'startColumn': first + 1, 'endLine': line,
            'endColumn': max(len(text), first + 1) + 1}


def fingerprint(key, seen):
    """primaryLocationLineHash: a hash of the rule, the file, the text of
    the line and the property, and how many results before this one had it."""
    rule, path, line, status, kind, prop = key
    h = hashlib.sha256('\0'.join((rule, path, source_line(path, line), status, kind, prop))
                       .encode('utf-8')).hexdigest()[:16]
    seen[h] += 1
    return f'{h}:{seen[h]}'


def models_text(models):
    ms = [m for m in eva.MODELS if m in models]
    if len(ms) == len(eva.MODELS):
        return f'at all {len(ms)} machine models'
    return 'at ' + (ms[0] if len(ms) == 1 else ', '.join(ms[:-1]) + ' and ' + ms[-1])


def not_pinned(s, pins):
    """The open properties of a run, as eva.py prints them, that its pinned block
    does not have, or has fewer times: each with how many (VERIFY-418)."""
    held = collections.Counter(eva.bare(x) for x in (pins or {}).get(s['program'], [])[1:])
    out = collections.Counter()
    for text in eva.details(s):
        if held[eva.bare(text)] > 0:
            held[eva.bare(text)] -= 1
        else:
            out[text] += 1
    return out


def merge(where_dir, out):
    summaries = {}
    for p in sorted(glob.glob(os.path.join(where_dir, '**', '*.json'), recursive=True)):
        try:
            s = load(p)
        except (OSError, ValueError):
            continue
        if isinstance(s, dict) and 'program' in s and 'model' in s:
            summaries[(s['model'], s['program'])] = (s, p[:-len('.json')] + '.sarif')
    problems, files = [], 0
    measured = []                           # the runs no pin holds yet: not read, not uploaded
    kinds = collections.Counter()           # MdR's results, by kind
    levels = collections.Counter()          # and by level
    others = collections.Counter()          # its open results no pin holds, by model
    others_kind = collections.Counter()
    outside = 0
    alarms = alarms_matched = specs = specs_placed = 0
    errors_at = collections.Counter()       # MdR's results of level error, by place
    rules_all, driver = {}, {}
    merged = {}
    for model in eva.MODELS:
        pins = eva.read_pins(model)
        for program in eva.PROGRAMS:
            if (model, program) not in summaries:
                problems.append(f'{program} @ {model}: no summary')
                continue
            s, sarif = summaries[(model, program)]
            if str(s.get('pin', '')).startswith('measured'):
                measured.append(f'{program} @ {model}')
                continue
            try:
                doc = load(sarif)
            except FileNotFoundError:
                problems.append(f'{program} @ {model}: no SARIF')
                continue
            except (OSError, ValueError) as e:
                problems.append(f'{program} @ {model}: SARIF not read: {e}')
                continue
            files += 1
            results, rules, drv = results_of(doc)
            for k, v in rules.items():
                rules_all.setdefault(k, v)
            driver = driver or drv
            pool = collections.defaultdict(list)    # MdR's open results, by place
            spec_regions = {}                        # MdR's user-spec results' regions, by place
            for res in results:
                kind = res.get('kind') or 'fail'
                kinds[kind] += 1
                level = res.get('level') or 'warning'
                levels[level] += 1
                pl = place(res)
                if level == 'error' and res.get('ruleId') == 'user-spec':
                    errors_at[f'{pl[0]}:{pl[1]}' if pl else '(outside the repository)'] += 1
                if pl is not None and res.get('ruleId') == 'user-spec':
                    if pl[:2] not in spec_regions or (complete(pl[2]) and not complete(spec_regions[pl[:2]])):
                        spec_regions[pl[:2]] = pl[2]
                if kind not in OPEN_KINDS:
                    continue
                if pl is None:
                    outside += 1
                    continue
                pool[pl[:2]].append({'res': res, 'region': pl[2], 'used': False})
            new = not_pinned(s, pins)
            items = s.get('alarm_list', []) + s.get('program_calls', []) + s.get('library_calls', [])
            for item, text in zip(items, eva.details(s)):
                rule = rule_of(item)
                is_new = new[text] > 0
                new[text] -= is_new
                at = (item['file'], item['line'])
                if rule == 'user-spec':
                    # Report's table: MdR's SARIF gives an ACSL property the kind pass.
                    # The region is MdR's for a property at that place, else the line's.
                    specs += 1
                    specs_placed += at in spec_regions
                    region = spec_regions.get(at)
                    if region is not None and complete(region):
                        source = "Report's table, at MdR's region"
                    else:
                        region, source = line_region(*at), "Report's table, at the line"
                    mdr_text = ''
                else:
                    alarms += 1
                    cands = pool.get(at, [])
                    pick = next((c for c in cands if not c['used'] and c['res'].get('ruleId') == rule), None)
                    if pick is None:
                        have = sorted({c['res'].get('ruleId') or '?' for c in cands})
                        problems.append(f"{program} @ {model}: no open result of rule {rule} at "
                                        f"{item['file']}:{item['line']} for {item['kind']}: "
                                        f"{item['property'][:120]}"
                                        + (f" (MdR has {', '.join(have)} there)" if have else ''))
                        continue
                    pick['used'] = True
                    alarms_matched += 1
                    region, source = pick['region'], "MdR's SARIF, as Report's table"
                    if not complete(region):
                        region = line_region(*at)
                    mdr_text = (pick['res'].get('message') or {}).get('text') or ''
                key = (rule, item['file'], item['line'], item['status'], item['kind'], item['property'])
                e = merged.setdefault(key, {
                    'region': region, 'function': item['function'], 'models': set(),
                    'programs': set(), 'count': collections.Counter(), 'source': source,
                    'mdr': mdr_text, 'new': False})
                e['models'].add(model)
                e['programs'].add(program)
                e['count'][(model, program)] += 1
                e['new'] = e['new'] or is_new
            for cands in pool.values():
                for c in cands:
                    if not c['used']:
                        others[model] += 1
                        others_kind[c['res'].get('kind') or 'fail'] += 1

    results, seen = [], collections.Counter()
    for key in sorted(merged, key=lambda k: (k[1], k[2], k[0], k[4], k[5])):
        rule, path, line, status, kind, prop = key
        e = merged[key]
        n = max(e['count'].values())
        programs = sorted(e['programs'])
        text = (f"Eva: {status}: {kind}: {prop[:300]}" + (f' ({n} on this line)' if n > 1 else '')
                + f". Function {e['function']}; program{'s' if len(programs) > 1 else ''} "
                + ', '.join(f'{p}.c' for p in programs) + '; ' + models_text(e['models']) + '.')
        results.append({
            'ruleId': rule,
            'level': 'error' if status.startswith('Invalid') else 'warning',
            'message': {'text': text},
            'locations': [{'physicalLocation': {'artifactLocation': {'uri': path},
                                                'region': e['region'] or {'startLine': line}}}],
            'partialFingerprints': {'primaryLocationLineHash': fingerprint(key, seen)},
            'properties': {'status': status, 'function': e['function'], 'pinned': not e['new'],
                           'models': [m for m in eva.MODELS if m in e['models']],
                           'programs': programs, 'source': e['source'], 'mdrMessage': e['mdr']},
        })
    fresh = [r for r in results if not r['properties']['pinned']]
    rule_counts = collections.Counter(r['ruleId'] for r in results)
    sources = collections.Counter(r['properties']['source'] for r in results)
    rules = [{'id': r, 'shortDescription': {'text': (rules_all.get(r) or r).rstrip('.') + '.'},
              'defaultConfiguration': {'level': 'warning'}} for r in sorted(rule_counts)]
    drv = {'name': driver.get('name') or 'frama-c',
           'informationUri': driver.get('informationUri') or 'https://frama-c.com', 'rules': rules}
    if driver.get('version') and 'omitted' not in driver['version']:
        drv['version'] = driver['version']
    def sarif_run(which, rows):
        return {'$schema': 'https://json.schemastore.org/sarif-2.1.0.json', 'version': '2.1.0',
                'runs': [{'tool': {'driver': drv}, 'results': rows,
                          'properties': {'from': f"14 · Eva's runs, {len(eva.PROGRAMS)} programs at "
                                                 f"{len(eva.MODELS)} machine models: {which}; the alarms from "
                                                 f"MdR's SARIF, the rest from Report's table "
                                                 f"(tools/eva/mdr.py, VERIFY-082, VERIFY-418)"}}]}
    written = ((out, sarif_run('the open properties that no pin holds', fresh)),
               (os.path.join(os.path.dirname(out), ALL), sarif_run('every open property', results)))
    expected = len(eva.MODELS) * len(eva.PROGRAMS) - len(measured)
    all_read = files == expected
    for path, doc in written:
        if all_read:
            with open(path, 'w', encoding='utf-8') as f:
                json.dump(doc, f, indent=1, ensure_ascii=False)
                f.write('\n')
        elif os.path.exists(path):
            os.remove(path)

    print(f'{"level":<8} {"rule":<18} {"place":<52} {"models":>6}  text')
    print(f'--- that no pin holds, for code scanning: {len(fresh)}')
    for r in fresh:
        loc = r['locations'][0]['physicalLocation']
        print(f"{r['level']:<8} {r['ruleId']:<18} {loc['artifactLocation']['uri']}:"
              f"{loc['region'].get('startLine')}  {r['message']['text'][:300]}")
    print(f'--- every one: {len(results)}')
    for r in results:
        loc = r['locations'][0]['physicalLocation']
        at = f"{loc['artifactLocation']['uri']}:{loc['region'].get('startLine')}"
        print(f"{r['level']:<8} {r['ruleId']:<18} {at:<52} {len(r['properties']['models']):>6}  "
              f"{r['message']['text'][:200]}")
    for p in problems:
        print('problem: ' + p)
    print("MdR's results of level error, by place, the 40 most:")
    for where_at, n in errors_at.most_common(40):
        print(f'  {n:6}  {where_at}')
    warnings = sum(1 for r in results if r['level'] == 'warning')
    lines = [
        ('mdr', f"mdr: MdR's SARIF for {files} of {expected} runs ({len(eva.PROGRAMS)} programs at "
                f"{len(eva.MODELS)} machine models): {sum(kinds.values())} results, "
                + ', '.join(f'{k} {kinds[k]}' for k in sorted(kinds)) + '; levels '
                + ', '.join(f'{k} {levels[k]}' for k in sorted(levels))
                + (f'; {len(measured)} more measured, not read' if measured else '')),
        ('mdr pins', f"mdr pins: the alarms, {alarms_matched} of {alarms}, have MdR's open result at "
                     f"their file and line, under their name; the assertions and preconditions, "
                     f"{specs}, are as Report's table holds them, MdR's SARIF giving an ACSL "
                     f"property the kind pass (MdR has a user-spec result at the place of "
                     f"{specs_placed})"),
        ('mdr upload', f"mdr upload: {len(fresh)} results for code scanning, which no pin holds; of "
                       f"{len(results)} open properties, {warnings} warning(s), "
                       f"{len(results) - warnings} error(s); rules "
                       + ', '.join(f'{r} {n}' for r, n in sorted(rule_counts.items()))
                       + '; ' + ', '.join(f'{k} {v}' for k, v in sorted(sources.items()))
                       + ('' if all_read else f'; {out} not written: a run has no SARIF')),
        ('mdr others', f"mdr others: MdR's open results no pin holds, not uploaded: {sum(others.values())} ("
                       + ', '.join(f'{k} {v}' for k, v in sorted(others_kind.items())) + '); '
                       + '; '.join(f'{m} {others[m]}' for m in eva.MODELS)
                       + (f'; {outside} open results outside the repository' if outside else '')
                       + f'; of level error, which MdR gives an invalid property, {sum(errors_at.values())} '
                         f'at {len(errors_at)} places, not uploaded either'),
    ]
    if problems:
        lines.append(('mdr problems', f'mdr problems: {len(problems)}'
                      + ('' if ENFORCE else ', report-only') + ': ' + '; '.join(problems)))
    with open(NOTICES, 'w', encoding='utf-8') as f:
        for title, msg in lines:
            f.write(f'::notice title={title}::{msg[:CUT]}\n')
    for _, msg in lines:
        print(msg)
    return 1 if (ENFORCE and problems) else 0


def main(argv):
    if len(argv) >= 2 and argv[1] == 'merge' and len(argv) <= 4:
        return merge(argv[2] if len(argv) > 2 else 'eva_out', argv[3] if len(argv) > 3 else 'eva.sarif')
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
