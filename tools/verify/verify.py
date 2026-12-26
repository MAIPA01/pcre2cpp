#!/usr/bin/env python3
"""Runs the checks of CI locally with the same CMake presets and prints only a short summary.

quick: clang-format, GCC C++17 debug build with tests, module interface and version consistency.
full: quick and clang C++23 and C++26 release, modules, sanitizers (GCC and clang), ThreadSanitizer, coverage, clang-tidy,
fuzzer, installation tests, single header and documentation. Only when asked for: benchmarks (--only bench) and the reflection of C++26 (--only reflection,
PCRE2CPP_VERIFY_GCC has to be GCC 16 or newer).

Compilers: PCRE2CPP_VERIFY_GCC (default g++), PCRE2CPP_VERIFY_CLANG (default clang++), PCRE2CPP_VERIFY_LLVM_COV (default llvm-cov).
Every step writes its whole output to build/verify/<step>.log, the summary shows the first error lines of a failed step.
Linux with Ninja, GCC, clang, clang-tidy, LLVM tools and doxygen is expected for the full mode.
"""
import argparse, hashlib, json, os, pathlib, re, shlex, shutil, subprocess, sys, time

ROOT = pathlib.Path(__file__).resolve().parents[2]
BUILD = ROOT / 'build'
LOGS = BUILD / 'verify'
GCC = os.environ.get('PCRE2CPP_VERIFY_GCC', 'g++')
CLANG = os.environ.get('PCRE2CPP_VERIFY_CLANG', 'clang++')
LLVM_COV = os.environ.get('PCRE2CPP_VERIFY_LLVM_COV', 'llvm-cov')
ERROR_LINE = re.compile(r'error:|error \(|FAILED|\*\*\*Failed|Assertion failed|warning:|below|Traceback|not found')


class StepFailed(Exception):
    pass


def run(log, *commands, cwd=ROOT):
    """Runs the commands one by one until the first failure."""
    for command in commands:
        log.write(f'$ {shlex.join(map(str, command))}\n')
        log.flush()
        result = subprocess.run(command, cwd=cwd, stdout=log, stderr=subprocess.STDOUT)
        if result.returncode != 0:
            raise StepFailed(f'exit code {result.returncode}')


def project_files(*patterns):
    """Tracked and new files of the patterns."""
    return subprocess.run(['git', 'ls-files', '-co', '--exclude-standard', *patterns], cwd=ROOT, capture_output=True,
                          text=True, check=True).stdout.splitlines()


def unchanged(log, paths, *commands):
    """Runs a generator and fails when it changed the files (the changes are kept)."""
    def files_hash():
        digest = hashlib.sha256()
        for name in sorted(project_files(*paths)):
            if (ROOT / name).is_file():
                digest.update(name.encode() + (ROOT / name).read_bytes())
        return digest.hexdigest()

    before = files_hash()
    run(log, *commands)
    if files_hash() != before:
        raise StepFailed(f'{" ".join(paths)} changed: commit the regenerated files')


def preset(log, args, name, *targets, test=True, options=()):
    """Configures the CMake preset, builds the targets (all by default) and runs its tests."""
    compiler = f'-DCMAKE_CXX_COMPILER={GCC if "-gcc-" in name else CLANG}'
    jobs = ['-j', str(args.jobs)]
    run(log, ['cmake', '--preset', name, compiler, *options],
        ['cmake', '--build', '--preset', name, *jobs, *(['--target', *targets] if targets else []), '--', '-k', '0'])
    if test:
        run(log, ['ctest', '--preset', name, *jobs, '--output-on-failure'])


def ci_value(name):
    """Value of an env variable of .github/workflows/ci.yml (e.g. the minimal coverage)."""
    text = (ROOT / '.github' / 'workflows' / 'ci.yml').read_text(encoding='utf-8')
    return re.search(rf'^\s*{name}:\s*"([^"]*)"', text, re.MULTILINE).group(1)


def step_format(log, args):
    run(log, ['clang-format', '--dry-run', '--Werror', *project_files('*.hpp', '*.cpp', '*.mpp')])


def step_gcc17(log, args):
    preset(log, args, 'linux-gcc-debug-cpp17')


def step_module_interface(log, args):
    # the generator needs the headers of the downloaded dependencies
    run(log, ['cmake', '--preset', 'linux-gcc-debug-cpp17', f'-DCMAKE_CXX_COMPILER={GCC}'])
    unchanged(log, ['src/module'], [sys.executable, 'tools/modules/generate_module.py', CLANG])


def step_version(log, args):
    text = (ROOT / 'CMakeLists.txt').read_text(encoding='utf-8')
    version = re.search(r'^\s*VERSION (\d+\.\d+\.\d+)\s*$', text, re.MULTILINE).group(1)
    unchanged(log, ['.'], [sys.executable, 'tools/update_version.py', version, '--keep-date'])


def step_clang23(log, args):
    preset(log, args, 'linux-clang-release-cpp23')


def step_clang26(log, args):
    preset(log, args, 'linux-clang-release-cpp26')


def step_modules(log, args):
    preset(log, args, 'linux-clang-modules')


def step_sanitizers(log, args):
    preset(log, args, 'linux-gcc-sanitizers')


def step_sanitizers_clang(log, args):
    preset(log, args, 'linux-clang-sanitizers')


def step_tsan(log, args):
    preset(log, args, 'linux-clang-thread-sanitizer')


def step_coverage(log, args):
    build = BUILD / 'linux-clang-coverage'
    shutil.rmtree(build / 'coverage_report', ignore_errors=True)
    # every test program first: the report target runs them but does not build them
    options = ('-DPCRE2CPP_BUILD_MODULES=ON',)
    preset(log, args, 'linux-clang-coverage', test=False, options=options)
    preset(log, args, 'linux-clang-coverage', 'coverage_report_pcre2cpp-tests', test=False, options=options)
    run(log, ['env', f'LLVM_COV={LLVM_COV}', sys.executable, 'tools/coverage/check_coverage.py', build,
              *(ci_value(f'COVERAGE_MIN_{kind}') for kind in ('LINES', 'FUNCTIONS', 'BRANCHES'))])


def step_tidy(log, args):
    preset(log, args, 'linux-clang-tidy', 'all', 'pcre2cpp_header_check', test=False)


def step_fuzz(log, args):
    preset(log, args, 'linux-clang-fuzzers', test=False)
    for fuzzer in sorted(path for path in (BUILD / 'linux-clang-fuzzers').rglob('fuzz_*')
                         if path.is_file() and os.access(path, os.X_OK)):
        corpus = LOGS / 'corpus' / fuzzer.name
        corpus.mkdir(parents=True, exist_ok=True)
        run(log, [fuzzer, corpus, f'-max_total_time={args.fuzz_seconds}', '-max_len=256', '-timeout=10', f'-artifact_prefix={LOGS}/'],
            cwd=LOGS)


def step_install(log, args):
    command = ['bash', './install_test.sh', f'-DCMAKE_CXX_COMPILER={CLANG}', '-DCMAKE_CXX_STANDARD=20']
    try:
        run(log, command, [*command, '-DPCRE2CPP_BUILD_MODULES=ON'])
    finally:
        for folder in (BUILD / 'install-lib', BUILD / 'install-test', ROOT / 'dist'):
            shutil.rmtree(folder, ignore_errors=True)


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
               for compiler, std in ((GCC, 17), (GCC, 20), (GCC, 23), (CLANG, 26))])


def step_docs(log, args):
    warnings = LOGS / 'doxygen-warnings.txt'
    # without graphviz the graphs (and the errors of too big ones) are checked only in CI
    settings = ((ROOT / 'Doxyfile').read_text(encoding='utf-8') +
                f'\nOUTPUT_DIRECTORY={LOGS / "docs"}\nWARN_LOGFILE={warnings}\nWARN_AS_ERROR=NO\n' +
                ('' if shutil.which('dot') else 'HAVE_DOT=NO\n'))
    (LOGS / 'docs').mkdir(exist_ok=True)
    log.write('$ doxygen -\n')
    log.flush()
    subprocess.run(['doxygen', '-'], cwd=ROOT, input=settings.encode(), stdout=log, stderr=subprocess.STDOUT, check=True)
    # an older local doxygen does not know some tags of the Doxyfile
    lines = [line for line in warnings.read_text(encoding='utf-8').splitlines() if 'unsupported tag' not in line]
    log.write('\n'.join(lines))
    if lines:
        raise StepFailed(f'{len(lines)} lines of doxygen warnings')


def step_reflection(log, args):
    preset(log, args, 'linux-gcc-reflection')


def step_bench(log, args):
    preset(log, args, 'linux-clang-benchmarks', 'pcre2cpp-benchmarks', test=False)
    program = next((BUILD / 'linux-clang-benchmarks').rglob('pcre2cpp-benchmarks'))
    run(log, [program, f'--benchmark_filter={args.bench_filter}', '--benchmark_repetitions=5',
              '--benchmark_report_aggregates_only=true', '--benchmark_min_time=0.05s'])


STEPS = {name[len('step_'):]: function for name, function in list(globals().items()) if name.startswith('step_')}
QUICK = ['format', 'gcc17', 'module_interface', 'version']
FULL = QUICK + [name for name in STEPS if name not in (*QUICK, 'reflection', 'bench')]


def error_lines(path):
    """First error lines of a log (or its end when there are none)."""
    lines = path.read_text(encoding='utf-8', errors='replace').splitlines()
    found = list(dict.fromkeys(line.strip() for line in lines if ERROR_LINE.search(line)))
    return found[:25] if found else lines[-25:]


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('mode', nargs='?', choices=('quick', 'full'), default='quick')
    parser.add_argument('--only', nargs='+', help=f'run only these steps: {", ".join(STEPS)}')
    parser.add_argument('--skip', nargs='+', default=[], help='skip these steps')
    parser.add_argument('--jobs', type=int, default=os.cpu_count() or 2)
    parser.add_argument('--fuzz-seconds', type=int, default=20, help='time of every fuzzer')
    parser.add_argument('--bench-filter', default='.', help='regular expression of the names of benchmarks')
    parser.add_argument('--keep-going', action='store_true', help='run the next steps after a failure')
    args = parser.parse_args()

    unknown = [name for name in (*(args.only or ()), *args.skip) if name not in STEPS]
    if unknown:
        parser.error(f'unknown steps: {", ".join(unknown)}')
    selected = [name for name in args.only or (FULL if args.mode == 'full' else QUICK) if name not in args.skip]

    LOGS.mkdir(parents=True, exist_ok=True)
    failed = []
    for number, name in enumerate(selected, 1):
        start = time.monotonic()
        path = LOGS / f'{name}.log'
        with path.open('w', encoding='utf-8') as log:
            try:
                STEPS[name](log, args)
                error = None
            except (StepFailed, subprocess.CalledProcessError, OSError, StopIteration) as exception:
                error = str(exception) or type(exception).__name__
        print(f'{"FAIL" if error else "OK  "} {name:17} {time.monotonic() - start:6.0f} s', flush=True)
        if error:
            failed.append(name)
            print(f'     {error} ({path.relative_to(ROOT)})')
            print('\n'.join(f'     | {line[:220]}' for line in error_lines(path)), flush=True)
            if not args.keep_going:
                break
    print(f'\n{number - len(failed)}/{len(selected)} steps passed' + (f', failed: {", ".join(failed)}' if failed else ''))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
