#!/usr/bin/env python3
# Lists the registered tests by label and GoogleTest suite and summarizes line coverage per directory.
# Usage: tools/test-inventory.py [-b build/debug] [-c build/coverage/report/cobertura.xml] [-n 15]
import argparse
import collections
import json
import pathlib
import re
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parent.parent


def ctest_tests(build):
    out = subprocess.run(['ctest', '--test-dir', str(build), '--show-only=json-v1'],
                         check=True, capture_output=True, text=True).stdout
    tests = []
    for t in json.loads(out).get('tests', []):
        labels = []
        for p in t.get('properties', []):
            if p.get('name') == 'LABELS':
                labels = p.get('value', [])
        tests.append((t['name'], labels))
    return tests


def print_tests(build):
    tests = ctest_tests(build)
    by_label = collections.Counter(l[0] if l else '(ohne Label)' for _, l in tests)
    print(f'## Tests in {build} ({len(tests)})\n')
    print('| Label | Anzahl |\n|---|---|')
    for label, n in sorted(by_label.items(), key=lambda x: -x[1]):
        print(f'| `{label}` | {n} |')
    other = sorted(n for n, l in tests if not l)
    if other:
        print(f'\nOhne Label sind {", ".join(f"`{n}`" for n in other)}.')
    suites = collections.Counter(n.split('.', 1)[0] for n, l in tests if 'unit' in l and '.' in n)
    if suites:
        print(f'\n### GoogleTest-Suiten ({len(suites)})\n')
        print('| Suite | Tests |\n|---|---|')
        for s, n in sorted(suites.items(), key=lambda x: (-x[1], x[0])):
            print(f'| `{s}` | {n} |')


def area(fn):
    parts = fn.split('/')
    return '/'.join(parts[:2]) if len(parts) > 2 else fn


def pct(h, n):
    return f'{100 * h / n:.1f} %' if n else '0.0 %'


def print_coverage(xml, top):
    root = ET.parse(xml).getroot()
    areas = collections.defaultdict(lambda: [0, 0])
    files = []
    for c in root.iter('class'):
        fn = c.get('filename')
        lines = c.find('lines')
        n = len(lines)
        h = sum(1 for line in lines if int(line.get('hits')) > 0)
        areas[area(fn)][0] += h
        areas[area(fn)][1] += n
        files.append((fn, h, n))
    th = sum(h for _, h, _ in files)
    tn = sum(n for _, _, n in files)
    print(f'\n## Zeilenabdeckung ({pct(th, tn)}, {th} von {tn})\n')
    print('| Bereich | Getroffen | Zeilen | Anteil |\n|---|---|---|---|')
    for a, (h, n) in sorted(areas.items(), key=lambda x: -x[1][1]):
        print(f'| `{a}` | {h} | {n} | {pct(h, n)} |')
    print(f'\n### Die {top} größten Dateien ohne Abdeckung\n')
    print('| Datei | Zeilen |\n|---|---|')
    for fn, h, n in sorted((f for f in files if f[1] == 0), key=lambda x: -x[2])[:top]:
        print(f'| `{fn}` | {n} |')
    print(f'\n### Die {top} Dateien mit den meisten getroffenen Zeilen\n')
    print('| Datei | Getroffen | Zeilen | Anteil |\n|---|---|---|---|')
    for fn, h, n in sorted(files, key=lambda x: -x[1])[:top]:
        print(f'| `{fn}` | {h} | {n} | {pct(h, n)} |')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('-b', '--build', default=ROOT / 'build/debug', type=pathlib.Path)
    ap.add_argument('-c', '--coverage', default=ROOT / 'build/coverage/report/cobertura.xml', type=pathlib.Path)
    ap.add_argument('-n', '--top', default=15, type=int)
    args = ap.parse_args()
    print('# Testinventur\n')
    print_tests(args.build)
    if args.coverage.exists():
        print_coverage(args.coverage, args.top)
    else:
        print(f'\n{args.coverage} fehlt, zuerst `tools/coverage.sh` ausführen.', file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
