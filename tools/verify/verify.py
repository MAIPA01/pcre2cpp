#!/usr/bin/env python3
"""Runs the checks of the CI locally and prints only a short summary.

quick: clang-format, GCC C++17 debug build with tests, C++20 module and version consistency.
full: quick and clang C++23 and C++26 release, modules, sanitizers, ThreadSanitizer, coverage, clang-tidy, fuzzer, install test,
single header and documentation. Only when asked for: benchmarks (--only bench) and the reflection of C++26 (--only reflection,
g++ has to be GCC 16 or newer).

Every step writes its whole output to build/verify/<step>.log; the summary shows the first error lines of a failed
step. Linux with Ninja, GCC, clang, clang-tidy and LLVM tools is expected for the full mode.
"""
import argparse, hashlib, json, os, pathlib, re, shlex, shutil, subprocess, sys, time

ROOT = pathlib.Path(__file__).resolve().parents[2]
LOGS = ROOT / 'build' / 'verify'
ERROR_LINE = re.compile(r'error:|error \(|FAILED|\*\*\*Failed|Assertion failed|warning:|below|Traceback|changed:')


class StepFailed(Exception):
    pass


def run(log, *commands, cwd=ROOT):
    """Runs the commands one by one (a list is one command, a string a shell command) until the first failure."""
    for command in commands:
        log.write(f'$ {command if isinstance(command, str) else shlex.join(map(str, command))}\n')
        log.flush()
        result = subprocess.run(command, cwd=cwd, stdout=log, stderr=subprocess.STDOUT, shell=isinstance(command, str))
        if result.returncode != 0:
            raise StepFailed(f'exit code {result.returncode}')


def files_hash(*paths):
    """Hash of the tracked and new files of the paths (to find out whether a generator changed something)."""
    names = subprocess.run(['git', 'ls-files', '-co', '--exclude-standard', *paths], cwd=ROOT, capture_output=True,
                           text=True, check=True).stdout.split()
    digest = hashlib.sha256()
    for name in sorted(names):
        path = ROOT / name
        if path.is_file():
            digest.update(name.encode() + path.read_bytes())
    return digest.hexdigest()


def preset(log, name, jobs, *targets, test=True):
    """Configures the CMake preset, builds the targets (all by default) and runs its tests."""
    build = ['cmake', '--build', '--preset', name, '-j', str(jobs)] + (['--target', *targets] if targets else [])
    commands = [['cmake', '--preset', name], build + ['--', '-k', '0']]
    if test:
        commands.append(['ctest', '--preset', name, '-j', str(jobs), '--output-on-failure'])
    run(log, *commands)


def unchanged(log, paths, *commands):
    """Runs a generator and fails when it changed the files (the changes are kept)."""
    before = files_hash(*paths)
    run(log, *commands)
    if files_hash(*paths) != before:
        raise StepFailed(f'{" ".join(paths)} changed: commit the regenerated files')


def step_format(log, args):
    names = subprocess.run(['git', 'ls-files', '-co', '--exclude-standard', '*.hpp', '*.cpp', '*.mpp'], cwd=ROOT,
                           capture_output=True, text=True, check=True).stdout.split()
    run(log, ['clang-format', '--dry-run', '--Werror', *[n for n in names if not n.startswith('third_party/')]])


def step_gcc17(log, args):
    preset(log, 'linux-gcc-debug-cpp17', args.jobs)


def step_module(log, args):
    unchanged(log, ['src/module'], [sys.executable, 'tools/modules/generate_module.py', 'clang++'])


def step_version(log, args):
    text = (ROOT / 'CMakeLists.txt').read_text()
    version = re.search(r'^\s*VERSION ([0-9]+\.[0-9]+\.[0-9]+)\s*$', text, re.M).group(1)
    unchanged(log, ['.'], [sys.executable, 'tools/update_version.py', version, '--keep-date'])


def step_clang23(log, args):
    preset(log, 'linux-clang-release-cpp23', args.jobs)


def step_clang26(log, args):
    preset(log, 'linux-clang-release-cpp26', args.jobs)


def step_reflection(log, args):
    preset(log, 'linux-gcc-reflection', args.jobs)


def step_modules(log, args):
    preset(log, 'linux-clang-modules', args.jobs)


def step_sanitizers(log, args):
    preset(log, 'linux-gcc-sanitizers', args.jobs)


def step_tsan(log, args):
    preset(log, 'linux-clang-thread-sanitizer', args.jobs)


def step_coverage(log, args):
    build = ROOT / 'build' / 'linux-clang-coverage'
    shutil.rmtree(build / 'coverage_report', ignore_errors=True)
    # every test binary first: the report target runs them but does not rebuild them
    preset(log, 'linux-clang-coverage', args.jobs, 'all', test=False)
    preset(log, 'linux-clang-coverage', args.jobs, 'coverage_report_pcre2cpp-tests', test=False)
    run(log, [sys.executable, 'tools/coverage/check_coverage.py', build, '95', '95', '90'])


def step_tidy(log, args):
    preset(log, 'linux-clang-tidy', args.jobs, 'all', 'pcre2cpp_header_check', test=False)


def step_fuzz(log, args):
    preset(log, 'linux-clang-fuzzers', args.jobs, 'fuzz_regex', test=False)
    corpus = LOGS / 'corpus'
    corpus.mkdir(parents=True, exist_ok=True)
    fuzzer = next((ROOT / 'build' / 'linux-clang-fuzzers').rglob('fuzz_regex'))
    run(log, [fuzzer, corpus, f'-max_total_time={args.fuzz_seconds}', '-max_len=256', '-timeout=10',
              f'-artifact_prefix={LOGS}/'], cwd=LOGS)


def step_install(log, args):
    try:
        run(log, ['bash', 'install_test.sh', '-DCMAKE_CXX_COMPILER=clang++', '-DPCRE2CPP_BUILD_MODULES=ON'])
    finally:
        shutil.rmtree(ROOT / 'dist', ignore_errors=True)


def step_single_header(log, args):
    header = LOGS / 'pcre2cpp-single-header.hpp'
    run(log, [sys.executable, 'tools/single_header/make_single_header.py', 'src/include/pcre2cpp/pcre2cpp.hpp', header])
    # include directories of the dependencies from a configured build
    commands = json.loads((ROOT / 'build' / 'linux-gcc-debug-cpp17' / 'compile_commands.json').read_text())
    flags = shlex.split(next(c['command'] for c in commands if '/tests/' in c['file']))
    own = f'-I{ROOT / "src" / "include"}'
    includes = []
    for i, flag in enumerate(flags):
        if flag == '-isystem':
            includes += [flag, flags[i + 1]]
        elif flag.startswith(('-I', '-D')) and flag != own:
            includes.append(flag)
    run(log, *[[compiler, f'-std=c++{std}', '-fsyntax-only', '-include', header, *includes, '-x', 'c++', '/dev/null']
               for compiler, std in (('g++', 17), ('g++', 20), ('g++', 23), ('clang++', 26))])


def step_docs(log, args):
    warnings = LOGS / 'doxygen-warnings.txt'
    settings = (ROOT / 'Doxyfile').read_text() + f'\nOUTPUT_DIRECTORY={LOGS / "docs"}\nWARN_LOGFILE={warnings}\n'
    log.write('$ doxygen -\n')
    log.flush()
    subprocess.run(['doxygen', '-'], cwd=ROOT, input=settings.encode(), stdout=log, stderr=subprocess.STDOUT, check=True)
    # an older local doxygen does not know some tags of the Doxyfile
    lines = warnings.read_text().splitlines() if warnings.exists() else []
    text = '\n'.join(line for line in lines if 'unsupported tag' not in line)
    log.write(text)
    if text.strip():
        raise StepFailed(f'{len(text.splitlines())} doxygen warning lines')


def step_bench(log, args):
    preset(log, 'linux-clang-benchmarks', args.jobs, test=False)
    bench = next((ROOT / 'build' / 'linux-clang-benchmarks').rglob('pcre2cpp-benchmarks'))
    run(log, [bench, f'--benchmark_filter={args.bench_filter}', '--benchmark_repetitions=5',
              '--benchmark_report_aggregates_only=true', '--benchmark_min_time=0.2s'])


QUICK = ['format', 'gcc17', 'module', 'version']
FULL = QUICK + ['clang23', 'clang26', 'modules', 'sanitizers', 'tsan', 'coverage', 'tidy', 'fuzz', 'install', 'single_header', 'docs']
STEPS = {name[5:]: function for name, function in globals().items() if name.startswith('step_')}


def summary(log_path):
    """First error lines of a log (or its end when there are none)."""
    lines = log_path.read_text(errors='replace').splitlines()
    found = list(dict.fromkeys(line.strip() for line in lines if ERROR_LINE.search(line)))
    return found[:25] if found else lines[-25:]


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('mode', nargs='?', choices=['quick', 'full'], default='quick')
    parser.add_argument('--only', help=f'comma separated steps: {", ".join(STEPS)}')
    parser.add_argument('--skip', default='', help='comma separated steps to skip')
    parser.add_argument('--jobs', type=int, default=os.cpu_count() or 2)
    parser.add_argument('--fuzz-seconds', type=int, default=120)
    parser.add_argument('--bench-filter', default='.')
    parser.add_argument('--keep-going', action='store_true', help='run the next steps after a failure')
    args = parser.parse_args()

    steps = args.only.split(',') if args.only else (FULL if args.mode == 'full' else QUICK)
    steps = [s for s in steps if s not in args.skip.split(',')]
    unknown = [s for s in steps if s not in STEPS]
    if unknown:
        parser.error(f'unknown steps: {", ".join(unknown)}')

    LOGS.mkdir(parents=True, exist_ok=True)
    failed = False
    for name in steps:
        start = time.monotonic()
        log_path = LOGS / f'{name}.log'
        with log_path.open('w') as log:
            try:
                STEPS[name](log, args)
                error = None
            except (StepFailed, subprocess.CalledProcessError, OSError, StopIteration) as exception:
                error = str(exception) or type(exception).__name__
        print(f'{"FAIL" if error else "PASS"} {name:14} {time.monotonic() - start:7.1f}s', flush=True)
        if error:
            failed = True
            print(f'     {error} ({log_path.relative_to(ROOT)})')
            for line in summary(log_path):
                print(f'     | {line[:220]}')
            if not args.keep_going:
                break
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
