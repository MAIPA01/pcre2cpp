# Examples {#examples}

Every example is a program `pcre2cpp-example-<name>` built with `PCRE2CPP_BUILD_EXAMPLES=ON` and a test
(`ctest -L examples`) which checks the output written in the comment at the top of the example.

## Basic match {#example_basic_match}

Checks if a text contains a match of a pattern. (`examples/basic_match/main.cpp`)

@include{lineno} basic_match/main.cpp

## Match with result {#example_match_with_result}

Finds a match after a search offset and reads its value and offsets. (`examples/match_with_result/main.cpp`)

@include{lineno} match_with_result/main.cpp

## Match at specified offset {#example_match_at_specified_offset}

Checks if a match starts exactly at an offset (anchored match). (`examples/match_at_specified_offset/main.cpp`)

@include{lineno} match_at_specified_offset/main.cpp

## Match at specified offset with result {#example_match_at_specified_offset_with_result}

Without a match at the offset the result has no value. (`examples/match_at_specified_offset_with_result/main.cpp`)

@include{lineno} match_at_specified_offset_with_result/main.cpp

## Match with indexed subexpression {#example_match_with_indexed_subexpression}

Reads the groups of a match by their index. (`examples/match_with_indexed_subexpression/main.cpp`)

@include{lineno} match_with_indexed_subexpression/main.cpp

## Match with named subexpression {#example_match_with_named_subexpression}

Reads named groups of a match. (`examples/match_with_named_subexpression/main.cpp`)

@include{lineno} match_with_named_subexpression/main.cpp

## Match all {#example_match_all}

Finds every match in a text. (`examples/match_all/main.cpp`)

@include{lineno} match_all/main.cpp

## Compile options {#example_compile_options}

Combines compile options with operator|. (`examples/compile_options/main.cpp`)

@include{lineno} compile_options/main.cpp

## UTF-16 and UTF-32 {#example_utf16_match}

u16regex and u32regex work like regex with their string types. (`examples/utf16_match/main.cpp`)

@include{lineno} utf16_match/main.cpp

## Error handling {#example_error_handling}

Compiles a pattern of a user, shows the error of a wrong one and reads the error code of a failed match. (`examples/error_handling/main.cpp`)

@include{lineno} error_handling/main.cpp

## JIT compilation {#example_jit_compile}

Compiles a pattern to machine code, matching becomes much faster. (`examples/jit_compile/main.cpp`)

@include{lineno} jit_compile/main.cpp

## Substitution {#example_substitute}

Replaces the first or every match, with groups and extended replacements. (`examples/substitute/main.cpp`)

@include{lineno} substitute/main.cpp

## DFA match {#example_dfa_match}

Finds every match at the first matching offset with the DFA algorithm. (`examples/dfa_match/main.cpp`)

@include{lineno} dfa_match/main.cpp

## Callouts {#example_callouts}

Calls a function from the pattern during matching, the function can reject a match. (`examples/callouts/main.cpp`)

@include{lineno} callouts/main.cpp

## Match context {#example_match_context}

Limits of matching (match, depth and heap limits). (`examples/match_context/main.cpp`)

@include{lineno} match_context/main.cpp

## Compile context {#example_compile_context}

Newline, extra options and limits of compiling. (`examples/compile_context/main.cpp`)

@include{lineno} compile_context/main.cpp

## Serialization {#example_serialization}

Saves compiled patterns as bytes and loads them without compiling. (`examples/serialization/main.cpp`)

@include{lineno} serialization/main.cpp

## Pattern conversion {#example_convert_pattern}

Converts globs and POSIX patterns to PCRE2 patterns. (`examples/convert_pattern/main.cpp`)

@include{lineno} convert_pattern/main.cpp

## Memory allocation {#example_general_context}

Allocates every memory block of a regex with a standard allocator. (`examples/general_context/main.cpp`)

@include{lineno} general_context/main.cpp

## Pattern and library information {#example_pattern_info}

Information about a compiled pattern and about the PCRE2 library. (`examples/pattern_info/main.cpp`)

@include{lineno} pattern_info/main.cpp

## Lazy ranges, split, replace and formatting {#example_match_range}

Reads every match without copies, splits a text, replaces matches with a function and formats results with fmt.
(`examples/match_range/main.cpp`)

@include{lineno} match_range/main.cpp

## Text checked once {#example_utf_safe_string_view}

Checks the UTF of a text once, the searches do not check it again. (`examples/utf_safe_string_view/main.cpp`)

@include{lineno} utf_safe_string_view/main.cpp

## Regex cache {#example_regex_cache}

Compiles patterns known at run time only once. (`examples/regex_cache/main.cpp`)

@include{lineno} regex_cache/main.cpp

## Names of enums {#example_enums}

Names of the values of enums, of a set of flags and loops over enums. (`examples/enums/main.cpp`)

@include{lineno} enums/main.cpp

## Named groups in a struct (C++26) {#example_to_struct}

Reads the named groups of every match into a struct, needs the reflection of C++26. (`examples/to_struct/main.cpp`)

@include{lineno} to_struct/main.cpp
