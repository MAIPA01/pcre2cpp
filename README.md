# pcre2cpp - PCRE2 C++ wrapper

[![CI](https://github.com/MAIPA01/pcre2cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/MAIPA01/pcre2cpp/actions/workflows/ci.yml)
[![Documentation](https://github.com/MAIPA01/pcre2cpp/actions/workflows/docs.yml/badge.svg)](https://maipa01.github.io/pcre2cpp/)
[![Coverage](https://img.shields.io/endpoint?url=https://maipa01.github.io/pcre2cpp/coverage/badge.json)](https://maipa01.github.io/pcre2cpp/coverage/)
[![Version](https://img.shields.io/github/v/tag/MAIPA01/pcre2cpp?sort=semver&label=version)](https://github.com/MAIPA01/pcre2cpp/tags)
[![License](https://img.shields.io/badge/license-BSD--3--Clause%20%2B%20attribution-blue)](LICENSE)
![C++](https://img.shields.io/badge/C%2B%2B-17%20%7C%2020%20%7C%2023%20%7C%2026-00599C?logo=cplusplus)
![Modules](https://img.shields.io/badge/C%2B%2B20%20modules-import%20pcre2cpp-00599C)
![CMake](https://img.shields.io/badge/CMake-3.23%2B-064F8C?logo=cmake)
![Header only](https://img.shields.io/badge/header--only-yes-success)
![PCRE2](https://img.shields.io/badge/PCRE2-10.50-blue)
![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey)
![Compilers](https://img.shields.io/badge/compilers-GCC%20%7C%20Clang%20%7C%20Apple%20Clang%20%7C%20MSVC%20%7C%20clang--cl-lightgrey)

## About

**pcre2cpp** is a C++ wrapper of the [PCRE2](https://github.com/PCRE2Project/pcre2) (Perl Compatible Regular
Expressions) library written in C. It provides an object-oriented interface to PCRE2 with the same functionality and
behavior and wraps the whole API of PCRE2: compiled patterns, matches with groups (by index and by name), all matches
of a text (also as a lazy range), split, replacement by a function, substitution, JIT, DFA matching, callouts, compile and match contexts (limits, newline, extra options),
custom memory allocation, character tables, conversion of globs and POSIX patterns, serialization of compiled patterns,
information about patterns and the library and every option of PCRE2, in UTF-8, UTF-16 and UTF-32. [Documentation](https://maipa01.github.io/pcre2cpp/ "Documentation"),
[coverage report](https://maipa01.github.io/pcre2cpp/coverage/ "Coverage")

## Requirements

- **C++ Standard**: **C++17** or newer. The newest available standard is detected automatically, the API is the same
  (only `to_struct` needs the reflection of C++26).
- **Supported Platforms**: **Windows, macOS and Linux** - tested with GCC, Clang, Apple Clang, MSVC and clang-cl.
- **Compilers**: the oldest versions tested in CI, older ones may work, but they are not supported:

  | Compiler                                             | C++17 | C++20 | C++23 | C++26 |
  |:-----------------------------------------------------|:-----:|:-----:|:-----:|:-----:|
  | GCC                                                  |   11  |   11  |   11  |   14  |
  | Clang                                                |   14  |   16  |   17  |   17  |
  | Apple Clang (Xcode)                                  |   16  |   16  |   16  |   16  |
  | MSVC 19.44, toolset 14.44 (Visual Studio 2022 17.14) |   ✓   |   ✓   |   ✓   |   ✓   |

  clang-cl: the version required by the standard library of the installed Visual Studio. `<ranges>` of libstdc++ needs
  Clang 16 in C++20 and Clang 17 in C++23, both cannot compile C++20 of libstdc++ 14 (use an older one). GCC 11 and 12
  with `-Wall` warn about `#pragma region` in the headers of a subproject, add it as `SYSTEM` (CMake 3.25+) to hide the
  warnings.
- **Dependencies**: [PCRE2](https://github.com/PCRE2Project/pcre2) 10.50 (an installed PCRE2: 10.47 or newer) and
  [mstd](https://github.com/MAIPA01/mstd)
  3.3.1 (with [fmt](https://github.com/fmtlib/fmt)), downloaded automatically with CPM (see `PCRE2CPP_PCRE2_EXTERNAL`
  and `PCRE2CPP_MSTD_EXTERNAL`).
- **CMake**: 3.23+ (3.28+ for C++ modules).

pcre2cpp is a header-only library, so `pcre2cpp::pcre2cpp` is an `INTERFACE` target which links PCRE2 (`PCRE2::8BIT`,
`PCRE2::16BIT`, `PCRE2::32BIT`, static or shared like `BUILD_SHARED_LIBS`). Only the optional C++ module is compiled
(`pcre2cpp::modules`, static library).

## Options

### Compilation defines options

You can enable an option using `#define option_name` or the CMake option `set(option_name ON CACHE BOOL "")`

| CMake option/C++ define name         | Description                                                         | Default |
|:-------------------------------------|:--------------------------------------------------------------------|:-------:|
| `PCRE2CPP_DISABLE_ASSERT_ON_RELEASE` | makes every assert of pcre2cpp `(void)0` in release builds (NDEBUG) |   OFF   |
| `PCRE2CPP_DISABLE_UTF8`              | disables UTF-8 support (8-bit PCRE2 library)                        |   OFF   |
| `PCRE2CPP_DISABLE_UTF16`             | disables UTF-16 support (16-bit PCRE2 library)                      |   OFF   |
| `PCRE2CPP_DISABLE_UTF32`             | disables UTF-32 support (32-bit PCRE2 library)                      |   OFF   |

Asserts (`pcre2cpp_assert`) report wrong use of pcre2cpp (a wrong pattern written in the program, a group which does not
exist): they write a message to stderr and stop debug builds (`_DEBUG` in MSVC, without `NDEBUG` in GCC and Clang), in
release builds the function returns an empty value.

Data from outside of the program can be wrong in a correct program. The functions for it return
`mstd::expected<value, pcre2cpp::error>` (`std::expected` for every standard) without an assert. An error has the code of
PCRE2 (`error_codes`), the offset of the error and `get_message()`:

```cpp
// recommended for a pattern of a user, a file, ...
if (const auto expression = pcre2cpp::regex::try_compile(user_pattern)) { expression->match(text); }
else { std::cerr << expression.error().get_message(); } // "error at 3 missing closing parenthesis"

// only a check, the regex is not needed (faster than compiling it)
const bool valid = pcre2cpp::is_pattern_valid(user_pattern);
```

If the regex will be needed later, it is better to use `try_compile` at once, because it compiles the pattern only once
(`is_pattern_valid` and then a constructor compile it twice).

The same type is returned by `regex_cache::try_get`, `utf_safe_string_view::try_create`, `convert_pattern`,
`substitute`, `replace`, `serialize`, `deserialize` and `get_serialized_patterns_count`. A match without a result is not
an error: `match` returns `false` and the result has its code (`get_error_code()`). Check the result before `value()` or
`error()`: reading the one which is not there fails an assert (undefined behavior in release builds). A result can be
compared with an error code: `regex::try_compile(user_pattern) == error_codes::MissingClosingParenthesis`.

pcre2cpp has no exceptions of its own and works without them (`-fno-exceptions`). Only exceptions of the C++ standard
library (e.g. `std::bad_alloc`) and of your functions (callouts, recursion guards, allocators) pass through it, the
objects stay valid.

### External libraries options

If you want to use installed libraries instead of the ones downloaded with CPM

| CMake option name         | Description                                                                  | Default |
|:--------------------------|:-----------------------------------------------------------------------------|:-------:|
| `PCRE2CPP_PCRE2_EXTERNAL` | Use an installed PCRE2 (find_package, 10.47 or newer, tested version: 10.50) |   OFF   |
| `PCRE2CPP_PCRE2_JIT`      | Build the downloaded PCRE2 with JIT support where the CPU supports it        |   ON    |
| `PCRE2CPP_MSTD_EXTERNAL`  | Use an installed mstd (find_package, tested and compatible version: 3.3.1)   |   OFF   |

The downloaded PCRE2 is the newest release (10.50), CI also tests the oldest supported one (10.47).
`-DPCRE2CPP_PCRE2_VERSION=x.y` downloads another release.

### Project developing options

These options are used while testing or changing code in the project

| CMake option name                  | Description                                                                    |          Default          |
|:-----------------------------------|:-------------------------------------------------------------------------------|:-------------------------:|
| `PCRE2CPP_BUILD_TESTS`             | Build pcre2cpp tests                                                           | `${PROJECT_IS_TOP_LEVEL}` |
| `PCRE2CPP_BUILD_MODULES`           | Build C++20 module (`import pcre2cpp;`)                                        |            OFF            |
| `PCRE2CPP_BUILD_EXAMPLES`          | Build examples (they are also tests)                                           | `${PROJECT_IS_TOP_LEVEL}` |
| `PCRE2CPP_BUILD_BENCHMARKS`        | Build `pcre2cpp-benchmarks` (Google Benchmark, build in Release)               |            OFF            |
| `PCRE2CPP_BUILD_COVERAGE`          | Add `coverage_report_pcre2cpp-tests` target (clang only)                       |            OFF            |
| `PCRE2CPP_BUILD_FUZZERS`           | Build libFuzzer target `fuzz_regex` (clang only)                               |            OFF            |
| `PCRE2CPP_ENABLE_SANITIZERS`       | Build tests with AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang)   |            OFF            |
| `PCRE2CPP_ENABLE_THREAD_SANITIZER` | Build tests with ThreadSanitizer (GCC/Clang)                                   |            OFF            |
| `PCRE2CPP_BUILD_DOCUMENTATION`     | Add `pcre2cpp_docs` target (doxygen), output: `<build>/docs/html`              |            OFF            |
| `PCRE2CPP_ENABLE_CLANG_TIDY`       | Run clang-tidy while building tests and `pcre2cpp_header_check`                |            OFF            |
| `PCRE2CPP_ENABLE_CLANG_FORMAT`     | Add `pcre2cpp_format` and `pcre2cpp_format_check` targets                      | `${PROJECT_IS_TOP_LEVEL}` |
| `PCRE2CPP_INSTALL`                 | Enables installation of this project                                           | `${PROJECT_IS_TOP_LEVEL}` |
| `PCRE2CPP_INSTALL_TEST`            | Builds tests against installed pcre2cpp (`CMAKE_PREFIX_PATH` must point to it) |            OFF            |

## Installation

### As subproject (CPM, FetchContent, add_subdirectory)

```cmake
CPMAddPackage("gh:MAIPA01/pcre2cpp@2.0.0")
# or: FetchContent_Declare(pcre2cpp GIT_REPOSITORY https://github.com/MAIPA01/pcre2cpp.git GIT_TAG v2.0.0)
#     FetchContent_MakeAvailable(pcre2cpp)
target_link_libraries(app PRIVATE pcre2cpp::pcre2cpp)
```

### Installed package

```shell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DPCRE2CPP_BUILD_TESTS=OFF -DPCRE2CPP_BUILD_EXAMPLES=OFF
cmake --build build
cmake --install build --prefix <install dir>
```

PCRE2, mstd and fmt downloaded with CPM are installed together with pcre2cpp. After installing, you can use
`find_package(pcre2cpp 2 REQUIRED)` and link `pcre2cpp::pcre2cpp`.

### Components

You can also include components `find_package(pcre2cpp COMPONENTS comp)`. They work the same way as
[Compilation defines options](#compilation-defines-options), but they provide separate targets you need to link.

| Component name         | Option                               | Target name                      |
|:-----------------------|:-------------------------------------|:---------------------------------|
| `no_assert_on_release` | `PCRE2CPP_DISABLE_ASSERT_ON_RELEASE` | `pcre2cpp::no_assert_on_release` |
| `no_utf8`              | `PCRE2CPP_DISABLE_UTF8`              | `pcre2cpp::no_utf8`              |
| `no_utf16`             | `PCRE2CPP_DISABLE_UTF16`             | `pcre2cpp::no_utf16`             |
| `no_utf32`             | `PCRE2CPP_DISABLE_UTF32`             | `pcre2cpp::no_utf32`             |
| `modules`              | `PCRE2CPP_BUILD_MODULES`             | `pcre2cpp::modules`              |

## C++ modules

With `PCRE2CPP_BUILD_MODULES=ON` (C++20, CMake 3.28+, Ninja or Visual Studio generator) pcre2cpp provides the module
interface unit `src/module/pcre2cpp.mpp`. Link `pcre2cpp::modules` (or `find_package(pcre2cpp COMPONENTS modules)` of
an installed package, the module is compiled in your project) and import it:

```cpp
import pcre2cpp;
```

Macros (`pcre2cpp_assert`, `PCRE2CPP_VERSION`, ...) cannot be exported by modules, include their headers
(`<pcre2cpp/config.hpp>`) to use them. `to_string(options)` of a set of flags and `mstd::enum_range` come from mstd
(`import mstd;` or `<mstd/flags.hpp>`). The module file is generated from the headers by
`tools/modules/generate_module.py`. Build modules with GCC with optimizations (e.g. `Release`): without them {fmt}
(used by mstd) uses `#pragma GCC optimize`, which GCC cannot write to a module
([GCC bug 108080](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=108080)). Asserts of a module built with GCC 15 are written
without the source location (a bug of GCC 15).

## Features

- `basic_regex<Utf>` (`regex`, `u8regex`, `u16regex`, `u32regex`): compiled pattern, `is_valid()` and the compile
  error (`get_error()`), number of groups, `try_compile()` for a pattern which can be wrong.
- `basic_error<Utf>` (`error`): the code of PCRE2, the offset and the message of an error, returned in `mstd::expected`.
- `match` (anywhere after an offset), `match_at` (exactly at an offset, anchored), `match_all` (every match, like the
  `/g` modifier of Perl, also with empty matches and UTF characters), `matches` (a lazy range of every match, read
  without copies), `split` (a lazy range of the parts between the matches) and `replace` (every match replaced by the
  text of a function). `split` can limit the number of splits, keep the groups of the separators and skip empty parts.
  The ranges are `std::ranges::view`s since C++20.
- `basic_match_result<Utf>`: matched value and groups by index and by name as views of the text (no copies), global /
  relative / in result offsets and sizes, mark and start character, error codes (`error_codes`) and their
  messages, `fmt::format("{:1} {:name:>6}", result)` for UTF-8. All groups at once (`get_sub_results_values()`, sizes,
  offsets) are lazy views without allocation (`to_vector()` copies them). The results of one `match_all` share one block of
  offsets. A result outlives the regex which created it, the searched text has to outlive the result (a temporary
  string is refused at compile time).
- `utf_safe_string_view`: the UTF of a text is checked once by PCRE2, the searches do not check it again.
- Comparisons: `regex == regex` (the text of the pattern and the settings which decide the matches, `get_pattern()`,
  `std::hash`), `result == result` (the same match of the same text, also `std::hash`), `result == error_codes::NoMatch`
  and `result == "text"`.
- `substitute(match, replacement)`: replaces a match found before (like `PCRE2_SUBSTITUTE_MATCHED` of the C API).
- `substitute`: the first or every match replaced (`$1`, `${name}`, extended replacements with case forcing),
  `basic_substitute_result` with the new text and the number of replacements or the error.
- JIT: `jit_compile()` (much faster matching, `pcre2_jit_match` is used when it is safe), `is_jit_available()`, JIT stack
  in the match context, `jit_free_unused_memory()`.
- `regex_cache` (optional): a pattern used many times is compiled (and JIT compiled) once, `get(pattern)` and
  `try_get(pattern)` return a copy of the cached regex (least recently used patterns are removed, safe for many threads).
- `dfa_match`: all matches at the first matching offset with the DFA algorithm (`basic_dfa_match_result`), shortest
  match, restart of partial matches.
- `compile_context`: newline, `\R`, limits of patterns, extra options (`extra_compile_options_bits`, every
  `PCRE2_EXTRA_*`), optimization directives, recursion guard, character tables of a locale (`character_tables`) and a
  custom allocator (`general_context` of `pcre2cpp::allocator`: raw functions or any standard allocator, e.g.
  `std::pmr::polymorphic_allocator`) used by every memory block of the regex.
- `basic_match_context`: match, depth, heap and offset limits, JIT stack, callouts of matches (`(?C1)`, `(?C"text")`),
  of substitutions and case callouts. Exceptions of callouts are rethrown after PCRE2 returns.
- `serialize` and `deserialize`: compiled patterns saved as bytes and loaded without compiling.
- `convert_pattern`: globs (`*.txt`, `src/**/*.cpp`) and POSIX basic and extended patterns converted to PCRE2 patterns.
- Information about a pattern (options, limits, first and last code units, minimum length, named groups, sizes, ...)
  and about PCRE2 (`get_pcre2_version()`, Unicode, JIT target, default limits, ...).
- `compile_options_bits`, `match_options_bits`, `dfa_match_options_bits`, `substitute_options_bits` and
  `jit_options_bits` combined with `operator|` (every option of PCRE2 10.50), `is_pattern_valid()`.
- A regex has no state of matching: the compiled pattern is shared by the copies and one regex can be used by many
  threads at the same time (a search without a result uses the match data of the thread, so it does not allocate; a
  JIT stack of a match context is created for every thread). `release_thread_match_data()` frees the memory which a
  thread keeps for its next searches.
- Enums: `to_string(value)` of every enum (a constant expression, `"UNKNOWN"` for a value without a name),
  `to_string(options)`, `operator<<` and `fmt::formatter` of a set of flags (`"Caseless | UTF"`), `None` and `All` of the flags,
  `MinNum` and `MaxNum` (the lowest and the highest value) of the other enums, `mstd::enum_range` over the values.
- C++17, C++20 (concepts, `std::span`, `std::ranges`), C++23 and C++26, the newest standard of the compiler is used.
  With C++26 the compiler shows the reason why a call is deleted (e.g. a temporary string) and `to_struct` reads the
  named groups into a struct (reflection).

## Usage Examples

Every example from [examples](./examples) is also a test. See the [examples page](https://maipa01.github.io/pcre2cpp/examples.html)
of the documentation for all of them.

### Basic Match

```cpp
#include <pcre2cpp/pcre2cpp.hpp>

const pcre2cpp::regex expression("\\d+");
expression.match("2");  // true
expression.match("a");  // false
expression.match("a2"); // true
```

### Match with Result

```cpp
const pcre2cpp::regex expression("\\d+");

pcre2cpp::match_result result;
if (expression.match("aa2", result, 2)) {
    result.get_result_value();         // "2"
    result.get_result_global_offset(); // 2
}
```

### Match at Specified Offset

```cpp
const pcre2cpp::regex expression("\\d+");
expression.match_at("aa2", 2); // true
expression.match_at("aa2", 1); // false
```

### Match with Indexed and Named Subexpressions

```cpp
const pcre2cpp::regex expression("(?<number>\\d+)(?<letter>[a-z])?");

pcre2cpp::match_result result;
if (expression.match("ab23", result, 1)) {
    result.get_sub_result_value(0);                 // "23"
    result.get_sub_result_value("number");          // "23"
    result.get_sub_result_global_offset("number");  // 2
    result.has_sub_value("letter");                 // false
    for (std::string_view group : result.get_sub_results_values()) {} // "23", "" (lazy, no allocation)
    const auto [number, letter] = result.get_sub_results_values<2>(); // "23", "" (the first two groups)
}
// C++26: if (const auto [number, letter] = result.get_sub_results_values<2>()) {} // true when the result has a value
```

### Named Groups in a Struct (C++26)

`<pcre2cpp/match/to_struct.hpp>` uses the reflection of C++26, which only GCC 16 supports now (`-std=c++26 -freflection`,
an experimental option). With other compilers the header is empty. It is not a part of `<pcre2cpp/pcre2cpp.hpp>` and of
the module.

```cpp
#include <pcre2cpp/match/to_struct.hpp>

struct request {
    int status = 0;                       // the whole text of the group has to be a number
    std::string_view path;                // a view of the searched text
    std::optional<std::string_view> note; // empty for a group without value
};

const pcre2cpp::regex expression("(?<status>\\d{3}) (?<path>\\S+)(?: (?<note>\\S+))?");
if (expression.match(text, result)) {
    const std::optional<request> read = pcre2cpp::to_struct<request>(result);
}
```

### Names of Enums

```cpp
to_string(pcre2cpp::error_codes::NoMatch);               // "NoMatch"
to_string(static_cast<pcre2cpp::newline_type>(100));     // "UNKNOWN"
to_string(pcre2cpp::compile_options_bits::Caseless | pcre2cpp::compile_options_bits::UTF); // "Caseless | UTF"
for (const auto newline : mstd::enum_range<pcre2cpp::newline_type>) { // <mstd/enums.hpp>
    to_string(newline);                                  // "Cr", "Lf", ...
}
pcre2cpp::compile_options(pcre2cpp::compile_options_bits::All).contains(options); // only known options
```

### Match All

```cpp
const pcre2cpp::regex expression("\\d+");

std::vector<pcre2cpp::match_result> results;
if (expression.match_all("Ala ma 23 lata i 3 koty", results)) {
    results[0].get_result_value(); // "23" at 7
    results[1].get_result_value(); // "3" at 17
}
```

### Substitution

```cpp
const pcre2cpp::regex expression("(?<user>\\w+)@(?<host>\\w+)");
expression.substitute("me@host", "${host}/${user}")->value; // "host/me"

const pcre2cpp::regex numbers("\\d+");
numbers.substitute("1 and 22", "<$0>", 0, pcre2cpp::substitute_options_bits::Global)->value; // "<1> and <22>"
```

### Results Are Views of the Text

```cpp
const pcre2cpp::regex expression("(?<key>\\w+)=(?<value>\\d+)");
const std::string text = "a=1; b=2";

std::vector<pcre2cpp::match_result> results;
expression.match_all(text, results);
results[1].get_sub_result_value("key");         // std::string_view "b" (a part of text)
std::string copy(results[1].get_result_value()); // a copy when the text will not exist

// expression.match(std::string("a=1"), results[0]); // compile error: the result would refer to a destroyed string
```

### Lazy Ranges, Split and Replace

```cpp
const pcre2cpp::regex pair("(?<key>\\w+)=(?<value>\\d+)");
const std::string text = "a=1 bb=22";

for (const pcre2cpp::match_result& match : pair.matches(text)) { // no copies, one match at a time
    match.get_sub_result_value("key"); // "a", then "bb"
}

const pcre2cpp::regex comma(",\\s*");
for (std::string_view part : comma.split("x, y,,z")) {} // "x", "y", "", "z"
comma.split("x, y,,z", 1);                                  // "x", "y,,z"
comma.split("x, y,,z", 0, pcre2cpp::split_options_bits::SkipEmpty); // "x", "y", "z"

pair.replace(text, [](const pcre2cpp::match_result& match) { return fmt::format("{:value}={:key}", match, match); }).value();
// "1=a 22=bb"
```

### JIT, Limits and Globs

```cpp
pcre2cpp::regex expression("(?<key>\\w+)=(?<value>\\d+)");
expression.jit_compile(); // false when JIT is not available, the regex works the same

pcre2cpp::match_context context;
context.set_match_limit(100'000);
expression.set_match_context(context);

pcre2cpp::convert_context paths;
paths.set_glob_separator('/');
const pcre2cpp::regex sources(
  pcre2cpp::convert_pattern("src/**/*.cpp", pcre2cpp::convert_options_bits::Glob, paths).value());
sources.match("src/a/main.cpp"); // true
```

### Regex Cache

Regexes are still created with their constructors. A `regex_cache` is an optional addition for patterns known only at
run time and used many times: a cached regex is returned in about 20 ns, compiling the same pattern takes about 1.3 µs
(8 µs with JIT).

```cpp
pcre2cpp::regex_cache cache(64, pcre2cpp::jit_options_bits::Complete); // 64 patterns, compiled with JIT
for (const auto& [rule, line] : rules) {
    if (cache.get(rule).match(line)) {} // compiled only the first time
}
```

### Offsets

![offsets graph](docs/images/offsets_graph.png "Offsets Graph")

## Benchmarks

`pcre2cpp-benchmarks` (`-DPCRE2CPP_BUILD_BENCHMARKS=ON -DCMAKE_BUILD_TYPE=Release`) compares pcre2cpp with the C API
of PCRE2 (the cost of the wrapper) and with `std::regex`: compiling, matching (also with JIT and DFA), matching with all
groups, all matches of a text, all matches of a long text (`match_all` with and without reading the values, the lazy
range `matches`, with and without JIT), `split`, `replace`, substitution, copying a regex and getting it from a
`regex_cache`. With JIT `matches`,
`split` and `replace` are as fast as the same loops of the C API. CI runs them on every change (artifact `benchmarks`), compare locally for
real numbers:

```shell
cmake --preset linux-clang-release-cpp20 -DPCRE2CPP_BUILD_BENCHMARKS=ON
cmake --build --preset linux-clang-release-cpp20 --target pcre2cpp-benchmarks
./build/linux-clang-release-cpp20/benchmarks/pcre2cpp-benchmarks
```

## Development

Presets for every supported platform are available in `CMakePresets.json` (`cmake --list-presets`):

```shell
cmake --preset linux-clang-debug-cpp23
cmake --build --preset linux-clang-debug-cpp23
ctest --preset linux-clang-debug-cpp23
```

Every standard from C++17 to C++26 has its presets. `linux-gcc-reflection` builds the tests with the reflection of C++26
(GCC 16). CMake knows no option of MSVC for C++26 yet, the `msvc-x64-*-cpp26` presets use `cmake/msvc_cxx26.cmake`.

- **All checks of CI locally**: `python3 tools/verify/verify.py quick` (format, GCC with C++17, module interface, version)
  or `full` (also Clang with C++23 and C++26, modules, sanitizers, ThreadSanitizer, coverage, clang-tidy, fuzzer, installation
  tests, single header and documentation), the same CMake presets as in CI. `--only bench` (benchmarks) and
  `--only reflection` (GCC 16) run only these steps, also `--skip`, `--keep-going`, `--jobs`; logs in
  `build/verify/<step>.log`.
- **Patches**: `python3 tools/patch/make_patch.py <base> <file> --message <text> --forbid <word>` commits the changes,
  writes `git format-patch` of the commits after the base and checks it with `git am` and `git apply` on a clean worktree.
- **Tests**: every test is built in three variants of the compile definitions (asserts, disabled asserts, only
  UTF-16): `pcre2cpp-tests`, `pcre2cpp-no-asserts-tests`, `pcre2cpp-utf16-only-tests`. `pcre2cpp-no-exceptions-test` is built with `-fno-exceptions`. Examples are tests too
  (`ctest -L examples`).
- **Formatting**: `cmake --build <build> --target pcre2cpp_format` (check only: `pcre2cpp_format_check`), clang-format 23.
- **Static analysis**: `-DPCRE2CPP_ENABLE_CLANG_TIDY=ON` (preset `linux-clang-tidy`), configuration in `.clang-tidy`
  (clang-tidy 23), also of the examples and the benchmarks, headers are checked through `pcre2cpp_header_check` (every header compiles on its own).
- **Coverage**: `-DPCRE2CPP_BUILD_COVERAGE=ON` and target `coverage_report_pcre2cpp-tests` (preset
  `linux-clang-coverage`), the report of `main` is published with the documentation
  ([coverage](https://maipa01.github.io/pcre2cpp/coverage/)).
- **Installation test**: `./install_test.sh` (`install_test.bat` on Windows) installs pcre2cpp and builds the tests
  against it.
- **Sanitizers**: `-DPCRE2CPP_ENABLE_SANITIZERS=ON` builds the tests with ASan and UBSan,
  `-DPCRE2CPP_ENABLE_THREAD_SANITIZER=ON` (preset `linux-clang-thread-sanitizer`) with TSan.
- **Fuzzing**: `-DPCRE2CPP_BUILD_FUZZERS=ON` (clang), then e.g. `<build>/tests/fuzz_regex -max_total_time=60`.
- **Module**: after changing the API run `python3 tools/modules/generate_module.py clang++` (CI checks that
  `src/module/pcre2cpp.mpp` is up to date).
- **Version**: `python3 tools/update_version.py vX.Y.Z` sets the version in `CMakeLists.txt`, `config.hpp` (with the
  date of the last update), `Doxyfile` and `README.md` and adds the `CHANGELOG.md` section to fill in.
- **Release**: push a tag `vX.Y.Z` (the same version as in `CMakeLists.txt`, `config.hpp` and `CHANGELOG.md`), GitHub
  Actions checks the versions and publishes a release with the changelog section, `.zip`/`.tar.gz` packages and a
  single header (`tools/single_header/make_single_header.py`).
- **Documentation**: built by GitHub Actions and published to [GitHub Pages](https://maipa01.github.io/pcre2cpp/) on
  every push to `main` (it is not stored in the repository). In the repository settings set *Pages → Source* to
  *GitHub Actions*. Locally: `-DPCRE2CPP_BUILD_DOCUMENTATION=ON` and target `pcre2cpp_docs`, or
  `mkdir -p build/docs && doxygen Doxyfile` (output: `build/docs/html`).

Changes between versions are listed in [CHANGELOG](./CHANGELOG.md "Changelog").

## License

This project is licensed under the **BSD 3-Clause License with Attribution Requirement**. See the [LICENSE](./LICENSE "License")
file for more details.

## Acknowledgments

This project uses the [PCRE2 library](https://github.com/PCRE2Project/pcre2 "PCRE2 GitHub repository"), distributed
under the BSD License ([LICENSE_PCRE2](./LICENSE_PCRE2)).
