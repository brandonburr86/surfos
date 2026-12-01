#!/usr/bin/env python3
"""What a TC=surf build did, sorted (11/30/26, the C toolchain, track rt).

    tests/cc/surfsort.py BUILD [--programs "names"] [--all]

BUILD is the folder make TC=surf built into (build/surf/O0). tests/cc/surfcc.py wrote a line there for every run
of cc and ld (surf-log.jsonl); the last line for an output counts. This prints which programs are there, and for
what failed its messages by cause: a message with the names and numbers in it taken out is a cause, with how
many files and lines it stopped and its first places. --all prints every place of every cause.
"""
import collections
import json
import os
import re
import sys

MESSAGE = re.compile(r'^(?P<file>[^:\n]+):(?P<line>\d+): (?P<kind>error|warning): (?P<text>.*)$', re.M)


def cause(text):
    """a message without what is particular to its place: quoted words, numbers"""
    text = re.sub(r"'[^']*'", "'...'", text)
    text = re.sub(r'"[^"]*"', '"..."', text)
    text = re.sub(r'\b\d+\b', 'N', text)
    return text


def main(argv):
    if len(argv) < 2:
        sys.exit(__doc__)
    build = argv[1]
    everything = '--all' in argv
    programs = argv[argv.index('--programs') + 1].split() if '--programs' in argv else None
    last = collections.OrderedDict()
    with open(os.path.join(build, 'surf-log.jsonl')) as f:
        for line in f:
            r = json.loads(line)
            last[(r['tool'], r.get('output') or ' '.join(r.get('sources', [])))] = r
    runs = list(last.values())
    cc = [r for r in runs if r['tool'] == 'cc']
    ld = [r for r in runs if r['tool'] == 'ld']
    ok = [r for r in cc if r['status'] == 0]
    print(f'compiled: {len(ok)} of {len(cc)} files; linked: {sum(r["status"] == 0 for r in ld)} of {len(ld)} programs tried')
    if ok:
        slow = max(ok, key=lambda r: r['seconds'])
        big = max(ok, key=lambda r: r.get('maxrss_kb', 0))
        print(f'  the longest compile: {slow["seconds"]} s ({slow["sources"][0]}); the largest: {big.get("maxrss_kb", 0) // 1024} MB '
              f'({big["sources"][0]}); all of them: {sum(r["seconds"] for r in ok):.0f} s')
    bindir = os.path.join(build, 'user', 'bin')
    there = sorted(os.listdir(bindir)) if os.path.isdir(bindir) else []
    there = [n for n in there if not n.startswith('.')]
    if programs is not None:
        print(f'programs there: {len([p for p in programs if p in there])} of {len(programs)}')
        print('  not there: ' + ' '.join(p for p in programs if p not in there))
    else:
        print(f'programs there: {len(there)}: ' + ' '.join(there))

    causes = collections.defaultdict(list)          # cause -> [(file, line, text, source)]
    other = []
    for r in cc:
        if r['status'] == 0:
            continue
        found = [m for m in MESSAGE.finditer(r.get('said', '')) if m.group('kind') == 'error']
        for m in found:
            causes[cause(m.group('text'))].append((m.group('file'), int(m.group('line')), m.group('text'), r['sources'][0] if r['sources'] else '?'))
        if not found:
            other.append(r)
    print(f'\ncc refused {sum(r["status"] != 0 for r in cc)} files, for {len(causes)} causes:')
    for text, places in sorted(causes.items(), key=lambda kv: (-len({p[3] for p in kv[1]}), kv[0])):
        files = sorted({p[3] for p in places})
        print(f'\n  [{len(files)} files, {len(places)} lines] {text}')
        for p in (places if everything else places[:3]):
            print(f'      {p[0]}:{p[1]}: {p[2]}')
        if everything:
            print('      files: ' + ' '.join(files))
    for r in other:
        said = r.get('said', '').strip().splitlines()
        print(f'\n  [status {r["status"]}, no error line] {" ".join(r["sources"])}: {said[-1] if said else "(nothing said)"}')

    bad = [r for r in ld if r['status'] != 0]
    print(f'\nld refused {len(bad)} programs:')
    lcauses = collections.defaultdict(list)
    for r in bad:
        lines = [l for l in r.get('said', '').splitlines() if l.strip()]
        for l in lines:
            lcauses[cause(l.split(': ', 1)[-1] if ': ' in l else l)].append((r['output'], l))
        if not lines:
            lcauses[f'status {r["status"]}, nothing said'].append((r['output'], ''))
    for text, places in sorted(lcauses.items(), key=lambda kv: -len(kv[1])):
        outs = sorted({os.path.basename(p[0] or '?') for p in places})
        print(f'\n  [{len(outs)} programs, {len(places)} lines] {text}')
        for p in (places if everything else places[:3]):
            print(f'      {p[1][:200]}')
        print('      programs: ' + ' '.join(outs))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
