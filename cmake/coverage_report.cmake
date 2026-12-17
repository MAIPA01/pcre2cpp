include_guard(GLOBAL)

# adds target coverage_report_<TEST_TARGET> which runs TEST_TARGET (and EXE_TARGETS) and generates
# source based coverage report of the code they use (sources of tests are ignored)
function(pcre2cpp_setup_coverage_report)
	cmake_parse_arguments(PARSE_ARGV 0 COVERAGE "" "TEST_TARGET;FORMAT;OUTPUT_DIR" "EXE_TARGETS")

	if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		message(FATAL_ERROR "Coverage report requires clang (llvm-cov), current compiler: ${CMAKE_CXX_COMPILER_ID}")
	endif()

	if(NOT DEFINED COVERAGE_TEST_TARGET OR NOT TARGET ${COVERAGE_TEST_TARGET})
		message(FATAL_ERROR "Please provide explicitly TEST_TARGET which is a target.")
	endif()

	# real path of compiler (e.g. /usr/bin/clang++-18 -> /usr/lib/llvm-18/bin/clang) is next to llvm tools
	get_filename_component(LLVM_BIN_DIR ${CMAKE_CXX_COMPILER} REALPATH)
	get_filename_component(LLVM_BIN_DIR ${LLVM_BIN_DIR} DIRECTORY)
	find_program(LLVM_PROFDATA NAMES llvm-profdata HINTS ${LLVM_BIN_DIR} REQUIRED)
	find_program(LLVM_COV NAMES llvm-cov HINTS ${LLVM_BIN_DIR} REQUIRED)

	if(NOT DEFINED COVERAGE_FORMAT)
		set(COVERAGE_FORMAT html)
	endif()

	if(NOT DEFINED COVERAGE_OUTPUT_DIR)
		set(COVERAGE_OUTPUT_DIR ${CMAKE_BINARY_DIR}/coverage_report)
	endif()

	set(EXE_TARGETS ${COVERAGE_TEST_TARGET} ${COVERAGE_EXE_TARGETS})
	set(PROFDATA_FILE ${COVERAGE_OUTPUT_DIR}/coverage.profdata)
	set(RUN_COMMANDS "")
	set(PROFRAWS "")
	set(EXE_FILES "")

	foreach(EXE_TARGET ${EXE_TARGETS})
		get_target_property(TARGET_TYPE ${EXE_TARGET} TYPE)
		if(NOT TARGET_TYPE STREQUAL "EXECUTABLE")
			message(FATAL_ERROR "${EXE_TARGET} must be an EXECUTABLE target")
		endif()

		target_compile_options(${EXE_TARGET} PRIVATE -fprofile-instr-generate -fcoverage-mapping -fcoverage-mcdc)
		target_link_options(${EXE_TARGET} PRIVATE -fprofile-instr-generate)

		set(PROFRAW ${COVERAGE_OUTPUT_DIR}/${EXE_TARGET}.profraw)
		list(APPEND PROFRAWS ${PROFRAW})
		list(APPEND EXE_FILES -object $<TARGET_FILE:${EXE_TARGET}>)
		list(APPEND RUN_COMMANDS COMMAND ${CMAKE_COMMAND} -E env LLVM_PROFILE_FILE=${PROFRAW} $<TARGET_FILE:${EXE_TARGET}>)
	endforeach()

	add_custom_target(coverage_report_${COVERAGE_TEST_TARGET}
		COMMAND ${CMAKE_COMMAND} -E rm -rf ${COVERAGE_OUTPUT_DIR}
		COMMAND ${CMAKE_COMMAND} -E make_directory ${COVERAGE_OUTPUT_DIR}
		${RUN_COMMANDS}
		COMMAND ${LLVM_PROFDATA} merge -sparse -output=${PROFDATA_FILE} ${PROFRAWS}
		COMMAND ${LLVM_COV} show ${EXE_FILES} -instr-profile=${PROFDATA_FILE} -format=${COVERAGE_FORMAT}
			-output-dir=${COVERAGE_OUTPUT_DIR} -ignore-filename-regex=[\\\\/]tests[\\\\/]|[\\\\/]examples[\\\\/]|[\\\\/]benchmarks[\\\\/]|[\\\\/]third_party[\\\\/]|[\\\\/]_deps[\\\\/]
			-show-mcdc -show-line-counts-or-regions -show-expansions -show-instantiations -show-directory-coverage
			-show-branches=percent
		COMMAND ${LLVM_COV} report ${EXE_FILES} -instr-profile=${PROFDATA_FILE}
			-ignore-filename-regex=[\\\\/]tests[\\\\/]|[\\\\/]examples[\\\\/]|[\\\\/]benchmarks[\\\\/]|[\\\\/]third_party[\\\\/]|[\\\\/]_deps[\\\\/]
		DEPENDS ${EXE_TARGETS}
		WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
		COMMENT "Generating coverage report (format: ${COVERAGE_FORMAT}) in ${COVERAGE_OUTPUT_DIR}"
		VERBATIM
	)
endfunction()
