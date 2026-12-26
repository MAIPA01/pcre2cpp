cmake_minimum_required(VERSION 3.23...4.1)
project(pcre2cpp
	VERSION 2.0.0
	DESCRIPTION "C++ wrapper of the PCRE2 library"
	HOMEPAGE_URL "https://github.com/MAIPA01/pcre2cpp"
	LANGUAGES CXX
)

# region OPTIONS
option(PCRE2CPP_BUILD_TESTS 					"Build pcre2cpp tests" 																	${PROJECT_IS_TOP_LEVEL})
option(PCRE2CPP_BUILD_MODULES 					"Build C++20 module (import pcre2cpp;), requires CMake 3.28+ and Ninja or Visual Studio" 	OFF)
option(PCRE2CPP_BUILD_EXAMPLES 					"Build examples (they are also tests)" 													${PROJECT_IS_TOP_LEVEL})
option(PCRE2CPP_BUILD_BENCHMARKS 				"Build benchmarks of pcre2cpp, PCRE2 C API and std::regex (Google Benchmark)" 			OFF)
option(PCRE2CPP_BUILD_COVERAGE 					"Enable coverage reporting (clang only)" 												OFF)
option(PCRE2CPP_BUILD_FUZZERS 					"Build libFuzzer targets of compiling and matching (clang only)" 						OFF)
option(PCRE2CPP_ENABLE_SANITIZERS 				"Build tests with AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang)" 			OFF)
option(PCRE2CPP_ENABLE_THREAD_SANITIZER 		"Build tests with ThreadSanitizer (GCC/Clang)" 											OFF)
option(PCRE2CPP_BUILD_DOCUMENTATION 			"Add documentation target (pcre2cpp_docs)" 												OFF)

option(PCRE2CPP_ENABLE_CLANG_TIDY 				"Run clang-tidy while building tests, examples, benchmarks and pcre2cpp_header_check" 	OFF)
option(PCRE2CPP_ENABLE_CLANG_FORMAT 			"Add clang-format targets (pcre2cpp_format, pcre2cpp_format_check)" 					${PROJECT_IS_TOP_LEVEL})

option(PCRE2CPP_INSTALL 						"Enables installation of this project" 													${PROJECT_IS_TOP_LEVEL})
option(PCRE2CPP_INSTALL_TEST 					"Builds tests against installed pcre2cpp (CMAKE_PREFIX_PATH must point to it)" 			OFF)

option(PCRE2CPP_MSTD_EXTERNAL 					"Use an installed mstd (find_package, tested and compatible version: 3.0.0)" 			OFF)
option(PCRE2CPP_PCRE2_EXTERNAL 					"Use an installed PCRE2 (find_package, 10.47 or newer, tested version: 10.50)" 			OFF)
option(PCRE2CPP_PCRE2_JIT 						"Build the downloaded PCRE2 with JIT support where the CPU supports it" 				ON)

option(PCRE2CPP_DISABLE_ASSERT_ON_RELEASE 		"Makes every assert of pcre2cpp (void)0 in release builds (NDEBUG)" 					OFF)
option(PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS 	"Throws exceptions instead of asserts" 													OFF)
option(PCRE2CPP_DISABLE_UTF8 					"Disables UTF-8 support (8-bit PCRE2 library)" 											OFF)
option(PCRE2CPP_DISABLE_UTF16 					"Disables UTF-16 support (16-bit PCRE2 library)" 										OFF)
option(PCRE2CPP_DISABLE_UTF32 					"Disables UTF-32 support (32-bit PCRE2 library)" 										OFF)
# endregion

if(PCRE2CPP_DISABLE_UTF8 AND PCRE2CPP_DISABLE_UTF16 AND PCRE2CPP_DISABLE_UTF32)
	message(FATAL_ERROR "pcre2cpp: at least one of UTF-8, UTF-16 and UTF-32 has to be enabled")
endif()

# C++ sources are not scanned for modules: targets that import modules turn it on (CXX_SCAN_FOR_MODULES), module
# interfaces (FILE_SET CXX_MODULES) are always scanned
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# full paths, because a module with the same name in the parent project's CMAKE_MODULE_PATH would be found first
include(${PROJECT_SOURCE_DIR}/cmake/third_party.cmake)

if(NOT PCRE2CPP_INSTALL_TEST)
	add_subdirectory(src)
endif()

if(PCRE2CPP_BUILD_TESTS OR PCRE2CPP_BUILD_COVERAGE OR PCRE2CPP_BUILD_FUZZERS)
	enable_testing()
	add_subdirectory(tests)
endif()

if(PCRE2CPP_BUILD_EXAMPLES AND NOT PCRE2CPP_INSTALL_TEST)
	add_subdirectory(examples)
endif()

if(PCRE2CPP_BUILD_BENCHMARKS AND NOT PCRE2CPP_INSTALL_TEST)
	add_subdirectory(benchmarks)
endif()

if(PCRE2CPP_BUILD_COVERAGE AND TARGET pcre2cpp-tests)
	include(${PROJECT_SOURCE_DIR}/cmake/coverage_report.cmake)
	# every test program (all variants, module tests and examples) is a part of one report
	get_property(PCRE2CPP_COVERAGE_EXE_TARGETS GLOBAL PROPERTY PCRE2CPP_COVERAGE_EXE_TARGETS)
	pcre2cpp_setup_coverage_report(TEST_TARGET pcre2cpp-tests EXE_TARGETS ${PCRE2CPP_COVERAGE_EXE_TARGETS} FORMAT html)
endif()

if(PCRE2CPP_ENABLE_CLANG_FORMAT)
	include(${PROJECT_SOURCE_DIR}/cmake/clang_format.cmake)
endif()

if(PCRE2CPP_BUILD_DOCUMENTATION)
	include(${PROJECT_SOURCE_DIR}/cmake/doxygen.cmake)
endif()
