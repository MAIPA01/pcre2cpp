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

Checks a pattern and reads the error code of a failed match. (`examples/error_handling/main.cpp`)

@include{lineno} error_handling/main.cpp
