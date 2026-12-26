#!/usr/bin/env python3
"""Sets the pcre2cpp version in every place that holds it and adds its section to CHANGELOG.md.

Usage: python3 tools/update_version.py vX.Y.Z [--keep-date] (or X.Y.Z)
Changes CMakeLists.txt, src/include/pcre2cpp/config.hpp (version and the date of the last update: today, --keep-date
keeps it), Doxyfile and README.md (CPM, FetchContent and find_package examples). The new CHANGELOG.md section gets
Added, Changed and Fixed headings: fill them in and remove the empty ones before the release (the release notes are
taken from this section). CI runs it with the version of CMakeLists.txt and --keep-date: nothing may change.
"""
import argparse, datetime, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parents[1]


def read(path):
    """Text of the file with its line endings (LF or CRLF) kept."""
    with open(ROOT / path, encoding='utf-8', newline='') as file:
        return file.read()


def write(path, text):
    with open(ROOT / path, 'w', encoding='utf-8', newline='') as file:
        file.write(text)


def replace(path, pattern, value, count=1):
    """Replaces group 1 of every match of pattern (exactly count matches, or at least one if count is None) by value."""
    text = read(path)
    matches = list(re.finditer(pattern, text, flags=re.MULTILINE))
    if (len(matches) != count) if count is not None else not matches:
        sys.exit(f'{path}: expected {count} match(es) of {pattern!r}, found {len(matches)}')
    for match in reversed(matches):
        text = text[:match.start(1)] + value + text[match.end(1):]
    write(path, text)


def main():
    parser = argparse.ArgumentParser(description='Sets the pcre2cpp version in every place that holds it.')
    parser.add_argument('version', help='vX.Y.Z or X.Y.Z')
    parser.add_argument('--keep-date', action='store_true', help='do not change the date of the last update')
    args = parser.parse_args()
    match = re.fullmatch(r'v?(\d+)\.(\d+)\.(\d+)', args.version)
    if not match:
        sys.exit('usage: python3 tools/update_version.py vX.Y.Z [--keep-date]')
    major, minor, patch = (int(part) for part in match.groups())
    version = f'{major}.{minor}.{patch}'

    replace('CMakeLists.txt', r'^\s*VERSION (\d+\.\d+\.\d+)\s*$', version)
    for name, value in (('MAJOR', major), ('MINOR', minor), ('PATCH', patch)):
        replace('src/include/pcre2cpp/config.hpp', rf'#define PCRE2CPP_VERSION_{name} (\d+)', str(value))
    if not args.keep_date:
        today = datetime.date.today()
        for name, value in (('DAY', today.day), ('MONTH', today.month), ('YEAR', today.year)):
            replace('src/include/pcre2cpp/config.hpp', rf'#define PCRE2CPP_LAST_UPDATE_{name}\s+(\d+)', str(value))
    replace('Doxyfile', r'^PROJECT_NUMBER\s*= (\S+)', version)
    replace('README.md', r'pcre2cpp@(\d+\.\d+\.\d+)', version)
    replace('README.md', r'GIT_TAG v(\d+\.\d+\.\d+)', version)
    replace('README.md', r'find_package\(pcre2cpp (\d+)', str(major), count=None)

    text = read('CHANGELOG.md')
    if re.search(rf'^## {re.escape(version)}\r?$', text, flags=re.MULTILINE):
        print(f'CHANGELOG.md already has section {version}')
    else:
        newline = '\r\n' if '\r\n' in text else '\n'
        section = f'## {version}\n\n### Added\n\n### Changed\n\n### Fixed\n\n'.replace('\n', newline)
        first = re.search(r'^## ', text, flags=re.MULTILINE)
        position = first.start() if first else len(text)
        write('CHANGELOG.md', text[:position] + section + text[position:])
        print(f'CHANGELOG.md: added section {version}, fill it in')
    print(f'version set to {version}')


if __name__ == '__main__':
    main()
