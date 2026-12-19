# Changelog

## 2.1.0

Support of the rest of the PCRE2 API used by applications (JIT, substitution, contexts, DFA, callouts,
serialization), every option of PCRE2 10.50 and faster finding of all matches. The API of 2.0.0 is unchanged (only
additions), so the minor version was increased.

### Added

- JIT: `basic_regex::jit_compile(jit_options)` (modes `Complete`, `PartialSoft`, `PartialHard`), `is_jit_compiled()`
  and `pcre2cpp::is_jit_available()`. The regex gets a new compiled pattern, so copies used by other threads are not
  affected. The downloaded PCRE2 is built with JIT where SLJIT supports the CPU (`PCRE2CPP_PCRE2_JIT`, default `ON`).
- Substitution: `basic_regex::substitute(text, replacement, offset, substitute_options, match_options)` returning
  `basic_substitute_result` (new text, number of replacements, error code with its offset in the replacement,
  `throw_error()` with `basic_substitute_result_exception`). Options: `Global`, `Extended`, `UnsetEmpty`,
  `UnknownUnset`, `Literal`, `Matched`, `ReplacementOnly` (the output grows as needed).
- Compile context: `compile_context` (newline `newline_type`, `\R` `bsr_type`, maximum pattern length and compiled
  size, maximum variable lookbehind, parentheses nesting limit, extra options, optimization directives
  `optimize_directive`, recursion guard) given to `basic_regex(pattern, options, context)` and `is_pattern_valid`.
- Extra compile options `extra_compile_options_bits` (every `PCRE2_EXTRA_*` option of PCRE2 10.50).
- Match context: `basic_match_context` (match, depth, heap and offset limits, JIT stack, callouts) set with
  `basic_regex::set_match_context`. Every copy of a regex creates its own PCRE2 match context and JIT stack.
- Callouts: `basic_match_context::set_callout` with `basic_callout_block` (groups, mark, positions, flags),
  substitution callouts (`set_substitute_callout`, `basic_substitute_callout_block`), case callouts of extended
  substitutions (`set_substitute_case_callout`, `substitute_case`) and `basic_regex::get_callouts()`
  (`basic_callout_info`). Exceptions thrown by callouts and the recursion guard are rethrown after PCRE2 returns.
- DFA matching: `basic_regex::dfa_match` with `dfa_match_options` (also `Shortest` and `Restart` of partial matches)
  returning `basic_dfa_match_result` (all matches at the first matching offset, the longest first). The workspace and
  the match data grow as needed.
- Serialization: `basic_regex::serialize()`, `serialize(regexes)`, `deserialize(bytes)` and
  `get_serialized_patterns_count(bytes)`.
- Views of matches: `basic_regex::match_all_views` returning `basic_match_views` (one vector of offsets for all matches,
  views `basic_match_view` with string views of the text, `to_match_result()`), and `for_each_match` calling a function
  for every match without allocations (a function returning `false` stops the search).
- Missing options of PCRE2: `compile_options_bits::ExtendedMore` and `AltExtendedClass`.
- Every runtime error code of PCRE2 in `match_error_codes` (DFA, JIT, substitution, serialization errors), including
  `PartialSubs` (PCRE2 10.48), `BadOffsetLimitValue` and `FreshMatchData` (PCRE2 10.50) when `pcre2.h` defines them.
- `basic_regex_exception(int error_code)`.
- Examples: JIT, substitution, DFA match, callouts, match and compile contexts, serialization, match views. Benchmarks of
  finding all matches of a long text (match_all, views, for_each_match, C API, with and without JIT), substitution,
  JIT and DFA matching.

### Changed

- PCRE2 10.50 instead of 10.47 (an installed PCRE2 has to be 10.47 or newer, `#error` for older versions).
- `match_all` collects the offsets of all matches first and creates the results in a vector of the right size: about
  20% faster.
- `match(text)` and `match_at(text)` (without a result) are no longer `noexcept`: they rethrow exceptions of callouts.
- `match_all` does not change the vector when a callout throws an exception.

### Fixed

- `PCRE2_ERROR_*` codes that PCRE2 returns for matches (e.g. JIT, DFA and substitution errors) have names in
  `match_error_codes`.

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
