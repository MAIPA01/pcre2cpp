#!/usr/bin/env python3
"""Sets the pcre2cpp version in every place that holds it and adds its section to CHANGELOG.md.

Usage: python3 tools/update_version.py vX.Y.Z (or X.Y.Z)
Changes CMakeLists.txt (project()), src/include/pcre2cpp/config.hpp (PCRE2CPP_VERSION_MAJOR/MINOR/PATCH and the date of
the last update: today), Doxyfile (PROJECT_NUMBER) and README.md (the CPM, FetchContent and find_package examples). The
new CHANGELOG.md section gets Added, Changed and Fixed headings: fill them in and remove the empty ones before the
release (the release notes are taken from this section). The tests compare the macros with the version of CMake, CI
runs this script with the current version and fails when it changes anything.
"""
import datetime, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
CONFIG = 'src/include/pcre2cpp/config.hpp'


def read(path):
    """Text of the file with its line endings (LF or CRLF) kept."""
    with open(ROOT / path, encoding='utf-8', newline='') as file:
        return file.read()


def write(path, text):
    with open(ROOT / path, 'w', encoding='utf-8', newline='') as file:
        file.write(text)


def replace(path, pattern, value, count=1):
    """Replaces group 1 of every match of pattern by value: exactly count matches, or at least one for count=None."""
    text = read(path)
    matches = list(re.finditer(pattern, text, flags=re.MULTILINE))
    if (len(matches) != count) if count is not None else not matches:
        sys.exit(f'{path}: expected {count or "some"} match(es) of {pattern!r}, found {len(matches)}')
    for match in reversed(matches):
        text = text[:match.start(1)] + value + text[match.end(1):]
    write(path, text)


def main():
    args = [arg for arg in sys.argv[1:] if arg != '--keep-date']
    match = re.fullmatch(r'v?(\d+)\.(\d+)\.(\d+)', args[0] if len(args) == 1 else '')
    if not match:
        sys.exit('usage: python3 tools/update_version.py vX.Y.Z [--keep-date]')
    major, minor, patch = (int(part) for part in match.groups())
    version = f'{major}.{minor}.{patch}'

    replace('CMakeLists.txt', r'^\s*VERSION (\d+\.\d+\.\d+)\s*$', version)
    for name, value in (('MAJOR', major), ('MINOR', minor), ('PATCH', patch)):
        replace(CONFIG, rf'^#define PCRE2CPP_VERSION_{name} (\d+)$', str(value))
    # --keep-date: only checks the version (CI), the date changes with a new version
    if '--keep-date' not in sys.argv:
        today = datetime.date.today()
        for name, value in (('DAY', today.day), ('MONTH', today.month), ('YEAR', today.year)):
            replace(CONFIG, rf'^#define PCRE2CPP_LAST_UPDATE_{name}\s+(\d+)$', str(value))
    replace('Doxyfile', r'^PROJECT_NUMBER\s*= (\S+)', version)
    replace('README.md', r'pcre2cpp@(\d+\.\d+\.\d+)', version, None)
    replace('README.md', r'GIT_TAG v(\d+\.\d+\.\d+)', version, None)
    replace('README.md', r'find_package\(pcre2cpp (\d+) REQUIRED\)', str(major), None)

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
