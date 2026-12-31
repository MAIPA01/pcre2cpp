include_guard(GLOBAL)

# versions of the dependencies (tested and compatible), also used by pcre2cppConfig.cmake
set(PCRE2CPP_MSTD_VERSION 3.3.1)
# the newest PCRE2, tested by CI (-DPCRE2CPP_PCRE2_VERSION=x.y builds with another release)
if(NOT DEFINED PCRE2CPP_PCRE2_VERSION)
	set(PCRE2CPP_PCRE2_VERSION 10.50)
endif()
# the oldest PCRE2 with every function and option used by pcre2cpp (find_package of an installed PCRE2)
set(PCRE2CPP_PCRE2_MIN_VERSION 10.47)

# code unit widths of PCRE2 used by pcre2cpp (8 = UTF-8, 16 = UTF-16, 32 = UTF-32)
set(PCRE2CPP_PCRE2_WIDTHS)
foreach(_pcre2cpp_width 8 16 32)
	if(NOT PCRE2CPP_DISABLE_UTF${_pcre2cpp_width})
		list(APPEND PCRE2CPP_PCRE2_WIDTHS ${_pcre2cpp_width})
	endif()
endforeach()

# the install test gets mstd and PCRE2 from the installed package of pcre2cpp (find_dependency)
if(NOT PCRE2CPP_INSTALL_TEST AND NOT PCRE2CPP_MSTD_EXTERNAL AND NOT TARGET mstd::mstd)
	set(_PCRE2CPP_DOWNLOAD_MSTD ON)
endif()

if(NOT PCRE2CPP_INSTALL_TEST AND NOT PCRE2CPP_PCRE2_EXTERNAL AND NOT TARGET pcre2-8 AND NOT TARGET pcre2-16
	AND NOT TARGET pcre2-32)
	set(_PCRE2CPP_DOWNLOAD_PCRE2 ON)
endif()

if((PCRE2CPP_BUILD_TESTS OR PCRE2CPP_BUILD_COVERAGE) AND NOT TARGET GTest::gtest_main)
	set(_PCRE2CPP_DOWNLOAD_GTEST ON)
endif()

if(PCRE2CPP_BUILD_BENCHMARKS AND NOT TARGET benchmark::benchmark_main)
	set(_PCRE2CPP_DOWNLOAD_BENCHMARK ON)
endif()

if(_PCRE2CPP_DOWNLOAD_MSTD OR _PCRE2CPP_DOWNLOAD_PCRE2 OR _PCRE2CPP_DOWNLOAD_GTEST OR _PCRE2CPP_DOWNLOAD_BENCHMARK)
	include(${CMAKE_CURRENT_LIST_DIR}/get_cpm.cmake)
endif()

# region DLL_DIRECTORY
# Windows looks for the DLLs of a program next to it: with shared libraries every program and DLL is in one directory
# (the same as the one of GoogleTest)
if(PROJECT_IS_TOP_LEVEL AND WIN32 AND BUILD_SHARED_LIBS AND NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
endif()
# endregion

# region MSTD
# mstd::flags (compile and match options), mstd assert macros; mstd adds fmt itself. Downloaded mstd and fmt are installed
# together with pcre2cpp, an external mstd is not.
if(_PCRE2CPP_DOWNLOAD_MSTD)
	CPMAddPackage(NAME mstd GITHUB_REPOSITORY MAIPA01/mstd VERSION ${PCRE2CPP_MSTD_VERSION} GIT_TAG v${PCRE2CPP_MSTD_VERSION}
		SYSTEM ON
		OPTIONS "MSTD_BUILD_TESTS OFF" "MSTD_ENABLE_CLANG_FORMAT OFF" "MSTD_INSTALL ${PCRE2CPP_INSTALL}"
	)
elseif(NOT PCRE2CPP_INSTALL_TEST AND NOT TARGET mstd::mstd)
	find_package(mstd ${PCRE2CPP_MSTD_VERSION} CONFIG REQUIRED)
endif()
# endregion

# region PCRE2
# PCRE2 is a C library: static or shared like BUILD_SHARED_LIBS, only the code unit widths enabled in pcre2cpp. The
# targets PCRE2::8BIT, PCRE2::16BIT and PCRE2::32BIT are the same as in the installed package of PCRE2.
if(_PCRE2CPP_DOWNLOAD_PCRE2)
	if(BUILD_SHARED_LIBS)
		set(_PCRE2CPP_PCRE2_STATIC OFF)
	else()
		set(_PCRE2CPP_PCRE2_STATIC ON)
	endif()

	set(_PCRE2CPP_PCRE2_WIDTH_OPTIONS)
	foreach(_pcre2cpp_width 8 16 32)
		if(_pcre2cpp_width IN_LIST PCRE2CPP_PCRE2_WIDTHS)
			list(APPEND _PCRE2CPP_PCRE2_WIDTH_OPTIONS "PCRE2_BUILD_PCRE2_${_pcre2cpp_width} ON")
		else()
			list(APPEND _PCRE2CPP_PCRE2_WIDTH_OPTIONS "PCRE2_BUILD_PCRE2_${_pcre2cpp_width} OFF")
		endif()
	endforeach()

	# JIT (basic_regex::jit_compile) where SLJIT supports the CPU (AUTO), matching works the same without it
	if(PCRE2CPP_PCRE2_JIT)
		set(_PCRE2CPP_PCRE2_JIT AUTO)
	else()
		set(_PCRE2CPP_PCRE2_JIT OFF)
	endif()

	# PCRE2 installs its library, headers and CMake package only together with pcre2cpp
	if(PCRE2CPP_INSTALL)
		set(_PCRE2CPP_PCRE2_EXCLUDE_FROM_ALL NO)
	else()
		set(_PCRE2CPP_PCRE2_EXCLUDE_FROM_ALL YES)
	endif()

	CPMAddPackage(NAME pcre2 GITHUB_REPOSITORY PCRE2Project/pcre2 VERSION ${PCRE2CPP_PCRE2_VERSION}
		GIT_TAG pcre2-${PCRE2CPP_PCRE2_VERSION} SYSTEM ON EXCLUDE_FROM_ALL ${_PCRE2CPP_PCRE2_EXCLUDE_FROM_ALL}
		OPTIONS ${_PCRE2CPP_PCRE2_WIDTH_OPTIONS}
			"BUILD_STATIC_LIBS ${_PCRE2CPP_PCRE2_STATIC}"
			"PCRE2_SUPPORT_UNICODE ON"
			"PCRE2_SUPPORT_JIT ${_PCRE2CPP_PCRE2_JIT}"
			"PCRE2_NEWLINE ANY"
			"PCRE2_BUILD_TESTS OFF"
			"PCRE2_BUILD_PCRE2GREP OFF"
			"PCRE2_SHOW_REPORT OFF"
			"PCRE2_STATIC_PIC ON"
	)

	foreach(_pcre2cpp_width ${PCRE2CPP_PCRE2_WIDTHS})
		if(TARGET pcre2-${_pcre2cpp_width} AND NOT TARGET PCRE2::${_pcre2cpp_width}BIT)
			get_target_property(_pcre2cpp_pcre2_target pcre2-${_pcre2cpp_width} ALIASED_TARGET)
			add_library(PCRE2::${_pcre2cpp_width}BIT ALIAS ${_pcre2cpp_pcre2_target})
		endif()
	endforeach()
elseif(NOT PCRE2CPP_INSTALL_TEST AND NOT TARGET PCRE2::8BIT AND NOT TARGET PCRE2::16BIT AND NOT TARGET PCRE2::32BIT)
	set(_PCRE2CPP_PCRE2_COMPONENTS)
	foreach(_pcre2cpp_width ${PCRE2CPP_PCRE2_WIDTHS})
		list(APPEND _PCRE2CPP_PCRE2_COMPONENTS ${_pcre2cpp_width}BIT)
	endforeach()
	find_package(PCRE2 ${PCRE2CPP_PCRE2_MIN_VERSION} CONFIG REQUIRED COMPONENTS ${_PCRE2CPP_PCRE2_COMPONENTS})
endif()
# endregion

# region GOOGLE_TEST
if(_PCRE2CPP_DOWNLOAD_GTEST)
	CPMAddPackage(NAME googletest GITHUB_REPOSITORY google/googletest GIT_TAG v1.17.0 SYSTEM ON
		OPTIONS "INSTALL_GTEST OFF" "gtest_force_shared_crt ON"
	)
	# googletest builds itself with -WX for MSVC and clang-cl, Clang 21+ warns in gtest-printers.h (char8_t to char32_t,
	# -Wcharacter-conversion, googletest issue 4762)
	if(MSVC)
		foreach(_pcre2cpp_target gtest gtest_main gmock gmock_main)
			if(TARGET ${_pcre2cpp_target})
				target_compile_options(${_pcre2cpp_target} PRIVATE /WX-)
			endif()
		endforeach()
	endif()
endif()
# endregion

# region GOOGLE_BENCHMARK
if(_PCRE2CPP_DOWNLOAD_BENCHMARK)
	CPMAddPackage(NAME benchmark GITHUB_REPOSITORY google/benchmark GIT_TAG v1.9.5 SYSTEM ON
		OPTIONS "BENCHMARK_ENABLE_TESTING OFF" "BENCHMARK_ENABLE_INSTALL OFF" "BENCHMARK_INSTALL_DOCS OFF"
			"BENCHMARK_ENABLE_WERROR OFF"
	)
endif()
# endregion
