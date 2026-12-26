# benchmarks of pcre2cpp against the C API of PCRE2 and std::regex (build in Release):
# cmake --build <build> --target pcre2cpp-benchmarks && <build>/benchmarks/pcre2cpp-benchmarks
if(PCRE2CPP_DISABLE_UTF8)
	message(STATUS "pcre2cpp benchmarks need UTF-8, they are not built")
	return()
endif()

if(NOT CMAKE_BUILD_TYPE STREQUAL "Release" AND NOT CMAKE_CONFIGURATION_TYPES)
	message(STATUS "pcre2cpp-benchmarks: CMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}, use Release for meaningful numbers")
endif()

file(GLOB PCRE2CPP_BENCHMARK_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*_benchmarks.cpp)
add_executable(pcre2cpp-benchmarks ${PCRE2CPP_BENCHMARK_SOURCES})
target_link_libraries(pcre2cpp-benchmarks PRIVATE pcre2cpp::pcre2cpp $<TARGET_NAME_IF_EXISTS:pcre2cpp_warnings>
	benchmark::benchmark_main
)

if(PCRE2CPP_ENABLE_CLANG_TIDY)
	include(${PROJECT_SOURCE_DIR}/cmake/clang_tidy.cmake)
	pcre2cpp_enable_clang_tidy(pcre2cpp-benchmarks)
endif()

# every benchmark runs once as a test (it only checks that they work, the numbers come from the benchmark program)
if(PCRE2CPP_BUILD_TESTS)
	add_test(NAME pcre2cpp-benchmarks-smoke COMMAND pcre2cpp-benchmarks --benchmark_min_time=1x)
	set_tests_properties(pcre2cpp-benchmarks-smoke PROPERTIES LABELS benchmarks)
endif()
