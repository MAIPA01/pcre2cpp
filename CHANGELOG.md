# Changelog

## 2.0.0

The project follows the standards of [mstd](https://github.com/MAIPA01/mstd) and the C++ wrapper of
[tinypbrt](https://github.com/MAIPA01/tinypbrt) (CMake, code style, tests, documentation, workflows). Parts of the API
and the CMake package changed, so the major version was increased (the installed package is compatible only with the
same major version - `SameMajorVersion`).

### Breaking changes

- mstd 2.1.2 instead of 1.5.6 (mstd 2 detects the C++ standard itself).
- The C++ standard is detected automatically: the `PCRE2CPP_ENABLE_CXX20` option, define and the `CXX20` component
  were removed. C++17 is still the minimum, older standards fail with `#error`.
- Repository layout: headers are in `src/include/pcre2cpp`, the C++20 module in `src/module`. The headers
  `<pcre2cpp/libs.hpp>` and `<pcre2cpp/pch.hpp>` were removed (every header includes what it uses).
- CMake package: components are lower case (`no_assert_on_release`, `exceptions`, `no_utf8`, `no_utf16`, `no_utf32`,
  new `modules`), the package is installed to `<prefix>/<libdir>/cmake/pcre2cpp` and links the CMake targets of PCRE2
  (`PCRE2::8BIT`, `PCRE2::16BIT`, `PCRE2::32BIT`).
- `pcre2cpp::pcre2cpp` no longer forces compile and link options on programs that use it (`-Werror`, `/WX`, `-O3`,
  `-flto`, `/fp:fast`, `-static`, coverage flags).
- `PCRE2CPP_VERSION_INT` is `major * 10000 + minor * 100 + patch` (like mstd).
- `PCRE2CPP_SHARED_LIBS` is no longer needed: PCRE2 functions are called directly, so static and shared PCRE2 work the
  same way.
- `basic_match_result` getters return references: `get_result()` (`const match_value_type&`), `get_result_value()`
  (`const string_type&`), `get_sub_results()` (`const sub_match_values&`). The constructors used by `basic_regex` are
  private.
- `match_all` returns `true` only when this call found a match (it returned `true` for any non-empty vector).
- Functions which allocate (`get_error_message()`, `get_sub_result_value()`, `get_sub_results_*()`, `match` with a
  result, `match_all`, constructors of exceptions) are no longer `noexcept`.
- Messages of failed asserts are written to stderr (they were not written anywhere). With
  `PCRE2CPP_DISABLE_ASSERT_ON_RELEASE` asserts are disabled only in release builds (`NDEBUG`).

### Deprecated

- `utf_type::UTF_8`, `utf_type::UTF_16`, `utf_type::UTF_32`: use `utf_type::Utf8`, `utf_type::Utf16`, `utf_type::Utf32`.
- `default_utf_type`: use `DefaultUtfType`.
- `basic_match_result::bad_offset`: use `basic_match_result::BadOffset`.

### Added

- `basic_regex::is_valid()`, `get_error_code()`, `get_error_offset()`, `get_error_message()` (compile errors in the
  assert mode) and `get_sub_expressions_count()`.
- `match_at` and `match_all` take match options.
- `tools/update_version.py vX.Y.Z`: sets the version in every place that holds it (CMake, `config.hpp` with the date
  of the last update, Doxyfile, README) and adds its section to this file; CI checks that the version is the same
  everywhere.
- CMake presets: IntelliSense mode of Visual Studio for clang (`windows-clang-x64`/`x86`) and MSVC
  (`windows-msvc-x64`) presets.
- C++20 module `import pcre2cpp;` (`PCRE2CPP_BUILD_MODULES`, `pcre2cpp::modules`, component `modules`).
- Header `<pcre2cpp/utils/string_utils.hpp>` (UTF conversions of messages) and `<pcre2cpp/utils/pattern_data.hpp>`
  (compiled pattern shared by regex copies and results).
- Tests of every function in four variants (asserts, exceptions, disabled asserts, only UTF-16) and every UTF type,
  coverage report, libFuzzer target, sanitizers, clang-tidy, install test, benchmarks with Google Benchmark, examples
  checked as tests, CMake presets, GitHub Actions (CI, documentation and coverage on GitHub Pages, releases).

### Fixed

- `match_all` never ended for patterns which match an empty string (e.g. `a*`): after an empty match the search
  continues at the next character (CR LF and the code units of one UTF character are skipped together).
- Named groups of UTF-16 and UTF-32 patterns had wrong names and indices (the name table has 1 code unit with the
  group number in the 16-bit and 32-bit libraries, not 2); group numbers above 255 were wrong in UTF-8.
- Compile and match options were converted to `bool` before they were passed to PCRE2 (`Caseless`, `Multiline`, ... had
  no effect).
- A pattern which could not be compiled crashed the constructor of `basic_regex` without exceptions; the regex is
  invalid now and never matches.
- `generate_error_message` returned 120 code units (the message and zeros), now only the message.
- `has_sub_value(name)` and the getters by name crashed for a default constructed result or a result with an error;
  getters of a missing group read out of range after a failed assert.
- `convert_any_utf_to_utf8` (messages of exceptions and asserts) cut characters outside ASCII to one byte.
- Copies of a regex shared one match data (a data race when they were used by different threads).
- `match_at` searched the whole text instead of an anchored match.
- `is_pattern_valid` did not compile in C++17 (missing `typename`), designated initializers were used in C++17 code.

## 1.3.0

- mstd library updated and tools for auto packing.
