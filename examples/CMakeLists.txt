# every example is a program pcre2cpp-example-<name> (examples/<name>/main.cpp) and a ctest test (label examples): the
# output has to contain the lines listed after "// Output:" in the comment at the top of main.cpp
set(PCRE2CPP_EXAMPLES
	basic_match
	match_with_result
	match_at_specified_offset
	match_at_specified_offset_with_result
	match_with_indexed_subexpression
	match_with_named_subexpression
	match_all
	match_range
	compile_options
	utf16_match
	error_handling
	jit_compile
	substitute
	dfa_match
	callouts
	match_context
	compile_context
	serialization
	convert_pattern
	general_context
	pattern_info
	utf_safe_string_view
	regex_cache
	enums
)

# reflection of C++26 is an experimental option of GCC 16 (preset linux-gcc-reflection)
if(CMAKE_CXX_FLAGS MATCHES "-freflection")
	list(APPEND PCRE2CPP_EXAMPLES to_struct)
endif()

# UTF-16 example needs UTF-8 (std::cout), UTF-16 and UTF-32
if(PCRE2CPP_DISABLE_UTF8 OR PCRE2CPP_DISABLE_UTF16 OR PCRE2CPP_DISABLE_UTF32)
	message(STATUS "pcre2cpp examples need UTF-8, UTF-16 and UTF-32, they are not built")
	return()
endif()

if(PCRE2CPP_ENABLE_CLANG_TIDY)
	include(${PROJECT_SOURCE_DIR}/cmake/clang_tidy.cmake)
endif()

foreach(PCRE2CPP_EXAMPLE ${PCRE2CPP_EXAMPLES})
	set(PCRE2CPP_EXAMPLE_TARGET pcre2cpp-example-${PCRE2CPP_EXAMPLE})
	set(PCRE2CPP_EXAMPLE_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/${PCRE2CPP_EXAMPLE}/main.cpp)
	add_executable(${PCRE2CPP_EXAMPLE_TARGET} ${PCRE2CPP_EXAMPLE_SOURCE})
	target_link_libraries(${PCRE2CPP_EXAMPLE_TARGET} PRIVATE pcre2cpp::pcre2cpp $<TARGET_NAME_IF_EXISTS:pcre2cpp_warnings>)

	if(PCRE2CPP_ENABLE_CLANG_TIDY)
		pcre2cpp_enable_clang_tidy(${PCRE2CPP_EXAMPLE_TARGET})
	endif()

	if(PCRE2CPP_BUILD_TESTS)
		# expected output: the comment lines after "// Output:" (every line has to be printed, in this order)
		file(STRINGS ${PCRE2CPP_EXAMPLE_SOURCE} PCRE2CPP_EXAMPLE_LINES)
		set(PCRE2CPP_EXAMPLE_OUTPUT "")
		set(PCRE2CPP_EXAMPLE_IN_OUTPUT FALSE)
		foreach(PCRE2CPP_EXAMPLE_LINE IN LISTS PCRE2CPP_EXAMPLE_LINES)
			if(PCRE2CPP_EXAMPLE_LINE STREQUAL "// Output:")
				set(PCRE2CPP_EXAMPLE_IN_OUTPUT TRUE)
			elseif(PCRE2CPP_EXAMPLE_IN_OUTPUT AND PCRE2CPP_EXAMPLE_LINE MATCHES "^// (.*)$")
				string(REGEX REPLACE "([][+.*()^$?|\\\\])" "\\\\\\1" PCRE2CPP_EXAMPLE_ESCAPED "${CMAKE_MATCH_1}")
				string(APPEND PCRE2CPP_EXAMPLE_OUTPUT "${PCRE2CPP_EXAMPLE_ESCAPED}\n")
			elseif(PCRE2CPP_EXAMPLE_IN_OUTPUT)
				break()
			endif()
		endforeach()
		if(PCRE2CPP_EXAMPLE_OUTPUT STREQUAL "")
			message(FATAL_ERROR "examples/${PCRE2CPP_EXAMPLE}/main.cpp has no \"// Output:\" comment")
		endif()

		add_test(NAME pcre2cpp-example-${PCRE2CPP_EXAMPLE} COMMAND ${PCRE2CPP_EXAMPLE_TARGET})
		set_tests_properties(pcre2cpp-example-${PCRE2CPP_EXAMPLE} PROPERTIES
			LABELS examples PASS_REGULAR_EXPRESSION "${PCRE2CPP_EXAMPLE_OUTPUT}"
		)
		set_property(GLOBAL APPEND PROPERTY PCRE2CPP_COVERAGE_EXE_TARGETS ${PCRE2CPP_EXAMPLE_TARGET})
	endif()
endforeach()
