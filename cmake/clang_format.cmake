include_guard(GLOBAL)

find_program(PCRE2CPP_CLANG_FORMAT_EXE NAMES clang-format)

if(NOT PCRE2CPP_CLANG_FORMAT_EXE)
	message(STATUS "clang-format not found, format targets will not be available")
	return()
endif()

file(GLOB_RECURSE PCRE2CPP_FORMAT_FILES CONFIGURE_DEPENDS
	${PROJECT_SOURCE_DIR}/src/*.hpp
	${PROJECT_SOURCE_DIR}/src/*.cpp
	${PROJECT_SOURCE_DIR}/src/*.mpp
	${PROJECT_SOURCE_DIR}/tests/*.hpp
	${PROJECT_SOURCE_DIR}/tests/*.cpp
	${PROJECT_SOURCE_DIR}/examples/*.cpp
	${PROJECT_SOURCE_DIR}/benchmarks/*.cpp
)

add_custom_target(pcre2cpp_format
	COMMAND ${PCRE2CPP_CLANG_FORMAT_EXE} -i --style=file ${PCRE2CPP_FORMAT_FILES}
	WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
	COMMENT "Formatting pcre2cpp sources with clang-format"
	VERBATIM
)

add_custom_target(pcre2cpp_format_check
	COMMAND ${PCRE2CPP_CLANG_FORMAT_EXE} --dry-run --Werror --style=file ${PCRE2CPP_FORMAT_FILES}
	WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
	COMMENT "Checking formatting of pcre2cpp sources with clang-format"
	VERBATIM
)
