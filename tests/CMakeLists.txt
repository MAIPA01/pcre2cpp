include(GoogleTest)

# region WARNINGS
# strict warnings only for code of this project (tests, examples, benchmarks), they are never forced on users of pcre2cpp
add_library(pcre2cpp_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" OR MSVC)
	target_compile_options(pcre2cpp_warnings INTERFACE /W4 /WX /permissive- /utf-8 /bigobj /Zc:__cplusplus
		$<$<CXX_COMPILER_ID:MSVC>:/Zc:preprocessor>
		# Visual Studio 2022 also reports constants in the conditions of asserts
		$<$<AND:$<CXX_COMPILER_ID:MSVC>,$<VERSION_LESS:$<CXX_COMPILER_VERSION>,19.50>>:/wd4127>
	)
else()
	target_compile_options(pcre2cpp_warnings INTERFACE -Wall -Wextra -Wpedantic -Werror
		# #pragma region is known since GCC 13, older ones report copies of std::vector inlined by -O3 (false positives)
		$<$<AND:$<CXX_COMPILER_ID:GNU>,$<VERSION_LESS:$<CXX_COMPILER_VERSION>,13>>:-Wno-unknown-pragmas>
		$<$<AND:$<CXX_COMPILER_ID:GNU>,$<VERSION_LESS:$<CXX_COMPILER_VERSION>,13>>:-Wno-stringop-overflow>
	)
endif()

if(PCRE2CPP_ENABLE_SANITIZERS OR PCRE2CPP_ENABLE_THREAD_SANITIZER)
	if(MSVC)
		message(FATAL_ERROR "PCRE2CPP_ENABLE_SANITIZERS and PCRE2CPP_ENABLE_THREAD_SANITIZER require GCC or Clang")
	endif()
	if(PCRE2CPP_ENABLE_SANITIZERS AND PCRE2CPP_ENABLE_THREAD_SANITIZER)
		message(FATAL_ERROR "ThreadSanitizer cannot be combined with AddressSanitizer")
	endif()
	if(PCRE2CPP_ENABLE_THREAD_SANITIZER)
		set(PCRE2CPP_SANITIZER_FLAGS -fsanitize=thread -fno-omit-frame-pointer)
	else()
		set(PCRE2CPP_SANITIZER_FLAGS -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
	endif()
	target_compile_options(pcre2cpp_warnings INTERFACE ${PCRE2CPP_SANITIZER_FLAGS})
	target_link_options(pcre2cpp_warnings INTERFACE ${PCRE2CPP_SANITIZER_FLAGS})
endif()
# endregion

# region PCRE2CPP_TARGET
# components of the installed package give the same definitions as the variants below
if(PCRE2CPP_INSTALL_TEST)
	find_package(pcre2cpp ${PROJECT_VERSION_MAJOR} REQUIRED COMPONENTS exceptions no_assert_on_release no_utf8 no_utf32)
	add_library(pcre2cpp_tested INTERFACE)
	target_link_libraries(pcre2cpp_tested INTERFACE pcre2cpp::pcre2cpp)
	set(PCRE2CPP_VARIANT_exceptions_COMPONENTS pcre2cpp::exceptions)
	set(PCRE2CPP_VARIANT_no_asserts_COMPONENTS pcre2cpp::no_assert_on_release)
	set(PCRE2CPP_VARIANT_utf16_only_COMPONENTS pcre2cpp::no_utf8 pcre2cpp::no_utf32)
else()
	add_library(pcre2cpp_tested ALIAS pcre2cpp)
endif()
# endregion

# region TESTS
# (only the fuzzers are built with PCRE2CPP_BUILD_FUZZERS without PCRE2CPP_BUILD_TESTS)
set(PCRE2CPP_GTEST_TESTS OFF)
if(PCRE2CPP_BUILD_TESTS OR PCRE2CPP_BUILD_COVERAGE)
	set(PCRE2CPP_GTEST_TESTS ON)
endif()

# The same tests are built for every variant of the compile definitions of pcre2cpp (every one is a separate program,
# because the definitions change the headers): asserts (default), exceptions, disabled asserts and only UTF-16.
file(GLOB_RECURSE PCRE2CPP_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*_tests.cpp)
list(FILTER PCRE2CPP_TEST_SOURCES EXCLUDE REGEX "/(modules|fuzz)/")
list(APPEND PCRE2CPP_TEST_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/test_environment.cpp)

set(PCRE2CPP_TEST_VARIANTS default exceptions no_asserts utf16_only)
set(PCRE2CPP_VARIANT_exceptions_DEFINITIONS PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
set(PCRE2CPP_VARIANT_no_asserts_DEFINITIONS PCRE2CPP_DISABLE_ASSERT_ON_RELEASE)
set(PCRE2CPP_VARIANT_utf16_only_DEFINITIONS PCRE2CPP_DISABLE_UTF8 PCRE2CPP_DISABLE_UTF32)

foreach(PCRE2CPP_VARIANT ${PCRE2CPP_TEST_VARIANTS})
	if(NOT PCRE2CPP_GTEST_TESTS)
		break()
	endif()

	if(PCRE2CPP_VARIANT STREQUAL "default")
		set(PCRE2CPP_TEST_TARGET pcre2cpp-tests)
	else()
		string(REPLACE "_" "-" PCRE2CPP_VARIANT_NAME ${PCRE2CPP_VARIANT})
		set(PCRE2CPP_TEST_TARGET pcre2cpp-${PCRE2CPP_VARIANT_NAME}-tests)
		# the pcre2cpp target of the project already has some of these definitions (PCRE2CPP_* options)
		if(NOT PCRE2CPP_INSTALL_TEST AND (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS OR PCRE2CPP_DISABLE_UTF8 OR
			PCRE2CPP_DISABLE_UTF16 OR PCRE2CPP_DISABLE_UTF32 OR PCRE2CPP_DISABLE_ASSERT_ON_RELEASE))
			continue()
		endif()
	endif()

	add_executable(${PCRE2CPP_TEST_TARGET} ${PCRE2CPP_TEST_SOURCES})
	target_link_libraries(${PCRE2CPP_TEST_TARGET} PRIVATE pcre2cpp_tested ${PCRE2CPP_VARIANT_${PCRE2CPP_VARIANT}_COMPONENTS}
		pcre2cpp_warnings GTest::gtest_main
	)
	if(NOT PCRE2CPP_INSTALL_TEST)
		target_compile_definitions(${PCRE2CPP_TEST_TARGET} PRIVATE ${PCRE2CPP_VARIANT_${PCRE2CPP_VARIANT}_DEFINITIONS})
	endif()
	# NDEBUG: a failed assert stops the debug builds of GCC and Clang, the tests also check what the functions return after it
	target_compile_definitions(${PCRE2CPP_TEST_TARGET} PRIVATE NDEBUG
		PCRE2CPP_TEST_PROJECT_VERSION="${PROJECT_VERSION}" PCRE2CPP_TEST_VARIANT="${PCRE2CPP_VARIANT}"
	)
	target_include_directories(${PCRE2CPP_TEST_TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	# clang-tidy cannot read a PCH of another clang version (e.g. clang-tidy 23 and Clang 18); clang has no coverage
	# mapping of the code of a PCH, so the coverage of the headers would come only from the examples
	if(NOT PCRE2CPP_ENABLE_CLANG_TIDY AND NOT PCRE2CPP_BUILD_COVERAGE)
		target_precompile_headers(${PCRE2CPP_TEST_TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/pch.hpp)
	endif()
	# the same tests of every variant have different names in ctest
	if(PCRE2CPP_VARIANT STREQUAL "default")
		gtest_discover_tests(${PCRE2CPP_TEST_TARGET} DISCOVERY_MODE PRE_TEST)
	else()
		gtest_discover_tests(${PCRE2CPP_TEST_TARGET} DISCOVERY_MODE PRE_TEST TEST_PREFIX "${PCRE2CPP_VARIANT}:")
	endif()

	if(NOT PCRE2CPP_VARIANT STREQUAL "default")
		set_property(GLOBAL APPEND PROPERTY PCRE2CPP_COVERAGE_EXE_TARGETS ${PCRE2CPP_TEST_TARGET})
	endif()
	list(APPEND PCRE2CPP_TEST_TARGETS ${PCRE2CPP_TEST_TARGET})
endforeach()
# endregion

# region NO_EXCEPTIONS_TEST
# pcre2cpp compiles and works without exceptions (GoogleTest needs them, so it is a program without it)
if(PCRE2CPP_GTEST_TESTS AND NOT MSVC AND NOT PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
	add_executable(pcre2cpp-no-exceptions-test ${CMAKE_CURRENT_SOURCE_DIR}/no_exceptions/no_exceptions.cpp)
	target_link_libraries(pcre2cpp-no-exceptions-test PRIVATE pcre2cpp_tested pcre2cpp_warnings)
	target_compile_options(pcre2cpp-no-exceptions-test PRIVATE -fno-exceptions)
	add_test(NAME pcre2cpp-no-exceptions-test COMMAND pcre2cpp-no-exceptions-test)
	set_property(GLOBAL APPEND PROPERTY PCRE2CPP_COVERAGE_EXE_TARGETS pcre2cpp-no-exceptions-test)
	list(APPEND PCRE2CPP_TEST_TARGETS pcre2cpp-no-exceptions-test)
endif()
# endregion

# region MODULE_TESTS
if(PCRE2CPP_GTEST_TESTS AND PCRE2CPP_BUILD_MODULES)
	if(PCRE2CPP_INSTALL_TEST)
		find_package(pcre2cpp ${PROJECT_VERSION_MAJOR} REQUIRED COMPONENTS modules)
	endif()
	add_executable(pcre2cpp-module-tests ${CMAKE_CURRENT_SOURCE_DIR}/modules/module_tests.cpp)
	target_link_libraries(pcre2cpp-module-tests PRIVATE pcre2cpp::modules pcre2cpp_warnings GTest::gtest_main)
	set_target_properties(pcre2cpp-module-tests PROPERTIES CXX_SCAN_FOR_MODULES ON)
	gtest_discover_tests(pcre2cpp-module-tests DISCOVERY_MODE PRE_TEST)
	set_property(GLOBAL APPEND PROPERTY PCRE2CPP_COVERAGE_EXE_TARGETS pcre2cpp-module-tests)
endif()
# endregion

# region FUZZERS
# libFuzzer targets, every one is also a short ctest (run them longer with: <target> -max_total_time=60)
if(PCRE2CPP_BUILD_FUZZERS)
	if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		message(FATAL_ERROR "PCRE2CPP_BUILD_FUZZERS requires clang (libFuzzer)")
	endif()
	file(GLOB PCRE2CPP_FUZZ_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/fuzz/fuzz_*.cpp)
	foreach(PCRE2CPP_FUZZ_SOURCE ${PCRE2CPP_FUZZ_SOURCES})
		get_filename_component(PCRE2CPP_FUZZ_NAME ${PCRE2CPP_FUZZ_SOURCE} NAME_WE)
		add_executable(${PCRE2CPP_FUZZ_NAME} ${PCRE2CPP_FUZZ_SOURCE})
		target_link_libraries(${PCRE2CPP_FUZZ_NAME} PRIVATE pcre2cpp_tested pcre2cpp_warnings)
		target_compile_options(${PCRE2CPP_FUZZ_NAME} PRIVATE -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all)
		target_link_options(${PCRE2CPP_FUZZ_NAME} PRIVATE -fsanitize=fuzzer,address,undefined)
		add_test(NAME ${PCRE2CPP_FUZZ_NAME} COMMAND ${PCRE2CPP_FUZZ_NAME} -runs=20000)
	endforeach()
endif()
# endregion

# region TOOLS
if(PCRE2CPP_ENABLE_CLANG_TIDY)
	include(${PROJECT_SOURCE_DIR}/cmake/clang_tidy.cmake)
	foreach(PCRE2CPP_TEST_TARGET ${PCRE2CPP_TEST_TARGETS})
		pcre2cpp_enable_clang_tidy(${PCRE2CPP_TEST_TARGET})
	endforeach()
	# the sources of the header check are generated in the build directory, so the configuration is given explicitly
	if(TARGET pcre2cpp_header_check)
		pcre2cpp_enable_clang_tidy(pcre2cpp_header_check CONFIG ${PROJECT_SOURCE_DIR}/.clang-tidy)
	endif()
endif()
# endregion
