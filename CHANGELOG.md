# Changelog

## 2.0.0

The project follows the standards of [mstd](https://github.com/MAIPA01/mstd) and the C++ wrapper of
[tinypbrt](https://github.com/MAIPA01/tinypbrt) (CMake, code style, tests, documentation, workflows) and wraps the whole
API of PCRE2 10.50. Match results are views of the searched text, parts of the API and the CMake package changed, so the
major version was increased (the installed package is compatible only with the same major version - `SameMajorVersion`).

### Breaking changes

- pcre2cpp has no exceptions of its own: the `PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS` option and define, the component
  `exceptions`, `basic_pcre2cpp_exception`, `basic_regex_exception`, `basic_match_result_exception`, `throw_error()` and
  the header `<pcre2cpp/exceptions/exceptions.hpp>` were removed. A wrong use is an assert, a function whose data can be
  wrong returns `expected` with the error (see Added). Exceptions of the C++ standard library (e.g. `std::bad_alloc`) and
  of functions of the user (callouts, recursion guards, allocators) still pass through.

  | Old                                                           | New                                                      |
  |:--------------------------------------------------------------|:---------------------------------------------------------|
  | `try { regex(pattern) } catch (const regex_exception& e)`     | `regex::try_compile(pattern)`, `error().get_message()`   |
  | `catch (const match_result_exception& e)` (a group)           | `has_sub_value(group)` before reading the group          |
  | `result.throw_error()`                                        | `result.has_error()`, `result.get_error_message()`       |
  | `<pcre2cpp/exceptions/exceptions.hpp>`                        | `<pcre2cpp/errors/error.hpp>` (`generate_error_message`) |
  | `match_error_codes`, `<pcre2cpp/match/match_error_codes.hpp>` | `error_codes`, `<pcre2cpp/errors/error_codes.hpp>`       |

- `match_error_codes` is `error_codes`: it has every error code of PCRE2, also of the compile errors and of the UTF check
  (`error_codes::MissingClosingParenthesis`, `error_codes::Utf8Err1`), and `None` is 0 (it was 1).
- Match results are views: `basic_match_result` keeps a view of the searched text and the offsets of the match (shared
  by all results of one `match_all`), not copies of the values. The text has to outlive the result. `get_result_value()`,
  `get_sub_result_value()` and `get_sub_results_values()` return string views, `get_result()` and `get_sub_results()`
  return values, `basic_match_value::value` is a string view. `match`, `match_at`, `match_all` and `dfa_match` with a
  result do not accept a temporary string (deleted overloads: the result would refer to a destroyed string).
  `basic_dfa_match_result` values are views too.
- A regex has no state of matching (it has no match data): `substitute_options_bits::Matched` is a wrong use (reported,
  `error_codes::Null`), `dfa_match_options_bits::Restart` continues the partial DFA match kept by the result (not
  by the regex), `get_heap_frames_size()` of the last match was replaced by the static
  `get_thread_heap_frames_size()`.
- `general_context` is created from a `pcre2cpp::allocator` (raw functions with user data or a standard allocator), not
  from two `std::function`s.
- PCRE2 10.50 instead of 10.47 (an installed PCRE2 has to be 10.47 or newer, `#error` for older versions).
- mstd 3.1.0 instead of 1.5.6 (mstd detects the C++ standard itself). `flags::operator bool` is `explicit`
  (`bool any = options;` needs `static_cast<bool>(options)`), a failed assert stops debug builds also with GCC and Clang.
- The C++ standard is detected automatically: the `PCRE2CPP_ENABLE_CXX20` option, define and the `CXX20` component
  were removed. C++17 is still the minimum, older standards fail with `#error`.
- Repository layout: headers are in `src/include/pcre2cpp`, the C++20 module in `src/module`. The headers
  `<pcre2cpp/libs.hpp>` and `<pcre2cpp/pch.hpp>` were removed (every header includes what it uses).
- CMake package: components are lower case (`no_assert_on_release`, `no_utf8`, `no_utf16`, `no_utf32`, new
  `modules`), the package is installed to `<prefix>/<libdir>/cmake/pcre2cpp` and links the CMake targets of PCRE2
  (`PCRE2::8BIT`, `PCRE2::16BIT`, `PCRE2::32BIT`).
- `pcre2cpp::pcre2cpp` no longer forces compile and link options on programs that use it (`-Werror`, `/WX`, `-O3`,
  `-flto`, `/fp:fast`, `-static`, coverage flags).
- `PCRE2CPP_VERSION_INT` is `major * 10000 + minor * 100 + patch` (like mstd).
- `PCRE2CPP_SHARED_LIBS` is no longer needed: PCRE2 functions are called directly, so static and shared PCRE2 work the
  same way.
- The constructors of `basic_match_result` used by `basic_regex` are private.
- `get_sub_results()`, `get_sub_results_values()`, `get_sub_results_sizes()` and the `get_sub_results_*_offsets()`
  functions return lazy views (`utils::sub_results_view`: `size()`, `operator[]`, iterators, `to_vector()`, a
  `std::ranges::view` since C++20) instead of vectors: nothing is allocated. The view keeps a copy of the result, so it
  can outlive the result. `named_sub_values_table` was removed.
- `match_all` returns `true` only when this call found a match (it returned `true` for any non-empty vector).
- `match(text)` and `match_at(text)` without a result are not `noexcept` (they rethrow exceptions of callouts), and the
  functions which allocate (`get_error_message()`, `get_sub_results_*()`, `match` with a result, `match_all`)
  are not `noexcept`.
- With `compile_options_bits::DupNames` a name refers to the first group with the name which has a value (it was always
  the first group with the name).
- Messages of failed asserts are written to stderr (they were not written anywhere). With
  `PCRE2CPP_DISABLE_ASSERT_ON_RELEASE` asserts are disabled only in release builds (`NDEBUG`).
- Renamed: `utf_type::UTF_8`, `UTF_16` and `UTF_32` to `utf_type::Utf8`, `Utf16` and `Utf32` (the old names were
  removed).

### Added

- `expected<Value, Error>` (`<pcre2cpp/errors/expected.hpp>`): a value or an error with the names of `std::expected`
  (`has_value()`, `value()`, `error()`, `value_or()`, `operator*`, `operator->`, `unexpected`), in every standard, and
  `basic_error<Utf>` (`error`): the code (`error_codes`), the offset and `get_message()`. Returned by
  `basic_regex::try_compile`, `serialize`, `deserialize`, `get_serialized_patterns_count` and `substitute`,
  `regex_cache::try_get`, `utf_safe_string_view::try_create` and `convert_pattern`.
- JIT: `basic_regex::jit_compile(jit_options)` (modes `Complete`, `PartialSoft`, `PartialHard`), `is_jit_compiled()`,
  `get_jit_options()`, `is_jit_available()` and `jit_free_unused_memory()`. The regex gets a new compiled pattern, so
  copies used by other threads are not affected. Matches use `pcre2_jit_match` (the JIT fast path) when every check of
  `pcre2_match` would pass. The downloaded PCRE2 is built with JIT where SLJIT supports the CPU (`PCRE2CPP_PCRE2_JIT`,
  default `ON`).
- Substitution: `basic_regex::substitute(text, replacement, offset, substitute_options, match_options)` returning
  `basic_substitute_result` (new text, number of replacements) or the error with its offset in the replacement. Options: `Global`, `Extended`, `UnsetEmpty`,
  `UnknownUnset`, `Literal`, `Matched`, `ReplacementOnly` (the output grows as needed).
- Compile context: `compile_context` (newline `newline_type`, `\R` `bsr_type`, maximum pattern length and compiled
  size, maximum variable lookbehind, parentheses nesting limit, extra options, optimization directives
  `optimize_directive`, recursion guard, character tables, allocator) given to `basic_regex(pattern, options, context)`
  and `is_pattern_valid`.
- Extra compile options `extra_compile_options_bits` (every `PCRE2_EXTRA_*` option of PCRE2 10.50).
- Match context: `basic_match_context` (match, depth, heap and offset limits, JIT stack, callouts) set with
  `basic_regex::set_match_context`. Every copy of a regex creates its own PCRE2 match context and JIT stack.
- Callouts: `basic_match_context::set_callout` with `basic_callout_block` (groups, mark, positions, flags),
  substitution callouts (`set_substitute_callout`, `basic_substitute_callout_block`), case callouts of extended
  substitutions (`set_substitute_case_callout`, `substitute_case`) and `basic_regex::get_callouts()`
  (`basic_callout_info`). Exceptions thrown by callouts, the recursion guard and
  allocators are rethrown after PCRE2 returns.
- DFA matching: `basic_regex::dfa_match` with `dfa_match_options` (also `Shortest` and `Restart` of partial matches)
  returning `basic_dfa_match_result` (all matches at the first matching offset, the longest first). The workspace and
  the match data grow as needed.
- Serialization: `basic_regex::serialize()`, `serialize(regexes, allocator)`, `deserialize(bytes, allocator)` and
  `get_serialized_patterns_count(bytes)`.
- Memory: `general_context` (custom allocation functions of every memory block of PCRE2 used by a regex, set with
  `compile_context::set_general_context`) and `character_tables` (`from_current_locale()`, `pcre2_maketables`, set with
  `compile_context::set_character_tables`, kept alive by the patterns).
- Pattern conversion: `convert_pattern` (globs, POSIX basic and extended patterns to PCRE2 patterns,
  `pcre2_pattern_convert`) with `convert_options` and `convert_context` (glob escape and separator, allocator).
- Information about a pattern (`pcre2_pattern_info`): `get_compile_options()`, `get_all_compile_options()`,
  `get_extra_compile_options()`, `get_back_reference_max()`, `get_bsr()`, `get_newline()`, limits of the pattern
  (`get_match_limit()`, `get_depth_limit()`, `get_heap_limit()`), `get_first_code_unit()`,
  `get_first_code_units_table()`, `is_start_of_line_anchored()`, `get_last_code_unit()`, `get_frame_size()`,
  `has_backslash_c()`, `has_cr_or_lf()`, `has_dup_names_changed()`, `get_jit_size()`, `can_match_empty()`,
  `get_max_lookbehind()`, `get_min_length()`, `get_size()`, `get_named_sub_expressions()`.
- Information about PCRE2 (`pcre2_config`): `get_pcre2_version()`, `get_pcre2_unicode_version()`,
  `get_pcre2_jit_target()`, `is_pcre2_unicode_supported()`, `is_pcre2_jit_supported()`, default newline, `\R` and
  limits, link size, compiled widths, size of character tables.
- Match results: `get_mark()` (`pcre2_get_mark`), `get_start_char_global_offset()` (`pcre2_get_startchar`) and
  `get_text()`. A match into the same result reuses its offsets (no allocation in a loop).
- `tools/verify/verify.py quick|full`: the checks of CI run locally with a short summary; `tools/patch/make_patch.py`:
  commits, writes one patch of the commits after a base commit and checks that it applies.
- Every option of PCRE2 10.50: `compile_options_bits::ExtendedMore` and `AltExtendedClass` were missing; every error
  code in `error_codes`, including `PartialSubs` (PCRE2
  10.48), `BadOffsetLimitValue` and `FreshMatchData` (PCRE2 10.50) when `pcre2.h` defines them.
- `basic_regex::try_compile()`: the regex of a pattern which can be wrong (from a user, a file) or its error, without an
  assert, also `regex_cache::try_get()`.
- `basic_regex::is_valid()`, `get_error()` (the compile error) and `get_sub_expressions_count()`.
- `match_at` and `match_all` take match options.
- `PCRE2CPP_PCRE2_VERSION` can be set to build with another release of PCRE2.
- Lazy ranges: `basic_regex::matches(text, offset, options)` (`basic_match_range`, every match read from the match
  data of the range without copies, the start character and the mark only when they are asked for) and
  `split(text, options)` (`basic_split_range`, the parts between the matches like `re.split` of Python); input ranges
  for range-based for loops, `std::ranges::view`s since C++20. A temporary regex or text is refused at compile time.
- `basic_regex::replace(text, function, offset, options)`: every match replaced by the text returned by a function.
- `basic_utf_safe_string_view` (`utf_safe_string_view`): the UTF of a text is checked once by PCRE2
  (`try_create()` returns the error of an invalid text), every function of a regex accepts it and does not check the text again (this
  also allows the JIT fast path).
- `fmt::formatter` of UTF-8 match results: `{}` the match, `{:1}` a group, `{:name}` a named group, a format of the
  string after a second colon (`{:name:>6}`).
- `pcre2cpp::allocator`: allocator functions of raw functions or an adapter of any standard allocator (e.g.
  `std::pmr::polymorphic_allocator`, `allocator::of<std::allocator<char>>()` for a stateless one), the concept
  `standard_allocator` since C++20.
- `basic_match_result::get_sub_result_index(name)`.
- `basic_regex::get_pattern()`, `operator==` (the text of the pattern, the compile options and the settings of the
  compile context which decide the matches; deserialized patterns are equal only to their copies), `get_hash()` and
  `std::hash<basic_regex>`.
- Comparisons of `basic_match_result` and `basic_dfa_match_result`: with a result (the same match of the same text or
  the same error), with an `error_codes` and with a text (the value of the match).
- `basic_regex::substitute(match, replacement, options)`: replaces a match found before (like
  `PCRE2_SUBSTITUTE_MATCHED`): the match is searched again with the offset and the options of its search (every result,
  also of `match_all`, keeps them: one search).
- `get_hash()` and `std::hash` of `basic_match_result` and `basic_dfa_match_result` (equal results have equal hashes).
- Benchmarks of `split` and `replace` with the same loops of the C API.
- `release_thread_match_data()`: frees the match data and the JIT stacks of the thread (also safe during a search).
- `split(text, max_splits, split_options, match_options)` with `split_options_bits::KeepGroups` and `SkipEmpty`.
- C++26: presets `*-cpp26`, CI with GCC 16 and Clang 23 and the reason of a deleted function in the error of the compiler
  (a temporary string, regex or allocator).
- `to_struct<T>(result)` (`<pcre2cpp/match/to_struct.hpp>`): named groups read into the members of a struct (numbers,
  strings, string views and `std::optional`), only with the reflection of C++26 (GCC 16, `-freflection`, preset
  `linux-gcc-reflection`).
- `result.get_sub_results_values<Count>()`: the first groups in structured bindings, without allocation.
- `to_string` of every enum (`constexpr`, `"UNKNOWN"` for a value without a name), `All` of every enum of flags and
  `MinNum` and `MaxNum` (the lowest and the highest value) of the other enums, also of the enums with gaps between the
  values. With mstd 3: `to_string(options)`, `operator<<` and `fmt::formatter` of a set of flags (`"Caseless | UTF"`),
  loops over the values (`mstd::enum_range<newline_type>`) and `operator&`, `operator^` and `operator~` of the bits.
- pcre2cpp works without exceptions (`-fno-exceptions`), it is checked by `pcre2cpp-no-exceptions-test`.
- Minimal versions of the compilers in `README.md`, tested in CI, preset `linux-clang-sanitizers`.
- `PCRE2CPP_ENABLE_THREAD_SANITIZER` (preset `linux-clang-thread-sanitizer`) and a CI job of the tests with
  ThreadSanitizer.
- `basic_regex_cache` (`regex_cache`, `<pcre2cpp/regex/regex_cache.hpp>`): optional cache of compiled patterns with a
  capacity (least recently used patterns are removed), a compile context and JIT options for every pattern, safe for many
  threads; `get(pattern, options)` returns a copy of the cached regex. Benchmarks of compiling with JIT and of the cache.
- `deserialize` and `get_serialized_patterns_count` take a `std::span<const uint8_t>` since C++20.
- `_PCRE2CPP_ENABLE_IF_TEMPLATE`, `_PCRE2CPP_CONSTEXPR20` and `_PCRE2CPP_CONSTEXPR23`: constraints are requires
  clauses since C++20 and `std::enable_if` in C++17 (like mstd).
- `tools/update_version.py vX.Y.Z`: sets the version in every place that holds it (CMake, `config.hpp` with the date
  of the last update, Doxyfile, README) and adds its section to this file; CI checks that the version is the same
  everywhere.
- CMake presets: IntelliSense mode of Visual Studio for clang (`windows-clang-x64`/`x86`) and MSVC
  (`windows-msvc-x64`) presets.
- C++20 module `import pcre2cpp;` (`PCRE2CPP_BUILD_MODULES`, `pcre2cpp::modules`, component `modules`).
- Header `<pcre2cpp/utils/string_utils.hpp>` (UTF conversions of messages) and `<pcre2cpp/utils/pattern_data.hpp>`
  (compiled pattern shared by regex copies and results).
- Tests of every function in three variants (asserts, disabled asserts, only UTF-16) and every UTF type,
  coverage report, libFuzzer target, sanitizers, clang-tidy, install test, benchmarks with Google Benchmark (also all
  matches of a long text, substitution, JIT and DFA), examples checked as tests (also JIT, substitution, DFA, callouts,
  contexts, serialization, pattern conversion, allocator, pattern information), CMake presets, GitHub Actions (CI,
  documentation and coverage on GitHub Pages, releases).

### Changed

- `match_all` keeps the offsets of all matches in one block and creates the results in a vector of the right size,
  checks the UTF of the text only once and does not change the vector when a callout throws an exception.
- A search without a result (`match(text)`, `match_all`, `substitute`) uses the match data of the thread (with the
  allocator of PCRE2), so it does not allocate and one regex can be used by many threads at the same time; exceptions
  of callouts are kept per thread. A JIT stack of a match context is created for every thread (and for every depth of
  nested searches in callouts) with `pcre2_jit_stack_assign` and a function, so a match context with a JIT stack can
  be used by many threads too.
- `dfa_match(text)` without a result uses the match data and the DFA workspace of the thread (no allocation).
- `split` without `KeepGroups` reads only the offsets of the match (one pair), not of every group.
- Names of groups are kept in two sorted vectors (views of the name table of PCRE2) and found by a binary search, not
  in an `unordered_map` of strings.
- Hashes use `mstd::hash_combine`, `hash_append` and `hash_range`.
- Less code without changing the API:
  - the aliases of the UTF types (`u8regex`, `u16regex`, `u32regex`, `regex`, ...) are declared with one macro;
  - `has_result()` and `get_error_message()` of the results (match, DFA) come from one base;
  - the groups of match results and of both callout blocks are read by one base (`basic_callout_block` got
    `get_sub_results_count()`; a group of a substitute callout which starts before the match has no value, like in a
    match result);
  - the functions of a group take its index or its name (`basic_sub_result_id`: an index, a string, a string view or a
    pointer), so every function has one version instead of two;
  - a temporary string is refused by the type of the text (`utils::basic_kept_subject`) instead of six deleted
    functions;
  - `utils::for_each_utf` replaces the code repeated for UTF-8, UTF-16 and UTF-32.

### Fixed

- `match_all` never ended for patterns which match an empty string (e.g. `a*`): the search continues like in
  `pcre2_substitute` (`pcre2_next_match`), so `match_all` finds the same matches as a global substitution.
- Named groups of UTF-16 and UTF-32 patterns had wrong names and indices (the name table has 1 code unit with the
  group number in the 16-bit and 32-bit libraries, not 2); group numbers above 255 were wrong in UTF-8.
- Compile and match options were converted to `bool` before they were passed to PCRE2 (`Caseless`, `Multiline`, ... had
  no effect).
- A pattern which could not be compiled crashed the constructor of `basic_regex` with asserts; the regex is
  invalid now and never matches.
- `generate_error_message` returned 120 code units (the message and zeros), now only the message.
- `has_sub_value(name)` and the getters by name crashed for a default constructed result or a result with an error;
  getters of a missing group read out of range after a failed assert.
- `convert_any_utf_to_utf8` (messages of asserts) cut characters outside ASCII to one byte.
- Copies of a regex shared one match data (a data race when they were used by different threads).
- `match_at` searched the whole text instead of an anchored match.
- The coverage of the headers was measured only by the examples: clang has no coverage mapping of the code of a
  precompiled header, so the tests are built without it in coverage builds.
- `is_pattern_valid` did not compile in C++17 (missing `typename`), designated initializers were used in C++17 code.

## 1.3.0

- mstd library updated and tools for auto packing.
