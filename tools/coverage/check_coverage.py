#!/usr/bin/env python3
"""Summary of the coverage report of pcre2cpp (target coverage_report_pcre2cpp-tests) and the check of minimal values.

Usage: python3 tools/coverage/check_coverage.py <build dir> [min lines] [min functions] [min branches] [--badge <file>]
Prints a Markdown table (lines, functions, branches, regions in % of the library code) and fails when a value is
below its minimum. --badge writes the shields.io endpoint JSON of the line coverage.
"""
import argparse, glob, json, os, pathlib, shutil, subprocess, sys

IGNORE = r'[\\/](tests|examples|benchmarks|third_party|_deps)[\\/]'


def llvm_cov():
    for name in (os.environ.get('LLVM_COV', ''), 'llvm-cov-18', 'llvm-cov'):
        if name and shutil.which(name):
            return name
    sys.exit('llvm-cov not found (set LLVM_COV)')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('build')
    parser.add_argument('minimums', nargs='*', type=float, default=[])
    parser.add_argument('--badge')
    args = parser.parse_args()

    build = pathlib.Path(args.build)
    profdata = build / 'coverage_report' / 'coverage.profdata'
    if not profdata.exists():
        sys.exit(f'{profdata} not found: build the target coverage_report_pcre2cpp-tests first')
    # tests first: llvm-cov uses the first program with a function, and an inline function which an example does not use
    # has no executions there
    programs = [p for folder, name in (('tests', 'pcre2cpp-*tests'), ('examples', 'pcre2cpp-example-*'))
                for p in sorted(glob.glob(str(build / folder / name)), key=lambda p: (len(p), p)) if os.access(p, os.X_OK)]
    objects = [programs[0]] + [arg for p in programs[1:] for arg in ('-object', p)]
    summary = json.loads(subprocess.run([llvm_cov(), 'export', '-summary-only', f'-instr-profile={profdata}',
                                         f'-ignore-filename-regex={IGNORE}', *objects],
                                        capture_output=True, text=True, check=True).stdout)
    totals = summary['data'][0]['totals']
    values = {kind: totals[kind]['percent'] for kind in ('lines', 'functions', 'branches', 'regions')}

    print('### Coverage\n')
    print('| Lines | Functions | Branches | Regions |')
    print('|---|---|---|---|')
    print('| ' + ' | '.join(f'{values[k]:.1f}%' for k in ('lines', 'functions', 'branches', 'regions')) + ' |')

    if args.badge:
        percent = values['lines']
        color = 'brightgreen' if percent >= 90 else 'green' if percent >= 75 else 'yellow' if percent >= 60 else 'red'
        pathlib.Path(args.badge).write_text(json.dumps(
            {'schemaVersion': 1, 'label': 'coverage', 'message': f'{percent:.1f}%', 'color': color}))

    failed = [f'{kind} {values[kind]:.1f}% < {minimum}%'
              for kind, minimum in zip(('lines', 'functions', 'branches'), args.minimums) if values[kind] < minimum]
    if failed:
        print('\n**Coverage below the minimum:** ' + ', '.join(failed))
        print('::error::Coverage below the minimum: ' + ', '.join(failed), file=sys.stderr)
        sys.exit(1)


if __name__ == '__main__':
    main()
