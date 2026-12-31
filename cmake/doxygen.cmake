include_guard(GLOBAL)

find_package(Doxygen OPTIONAL_COMPONENTS dot)

if(NOT DOXYGEN_FOUND)
	message(WARNING "Doxygen not found, documentation target will not be available.")
	return()
endif()

# Doxyfile from repository with output moved to the build directory (the last value of option wins)
file(READ ${PROJECT_SOURCE_DIR}/Doxyfile PCRE2CPP_DOXYFILE)
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
	"${PCRE2CPP_DOXYFILE}\nPROJECT_NUMBER = ${PROJECT_VERSION}\nOUTPUT_DIRECTORY = ${CMAKE_CURRENT_BINARY_DIR}/docs\n"
)

add_custom_target(pcre2cpp_docs
	COMMAND Doxygen::doxygen ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
	WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
	COMMENT "Generating documentation in ${CMAKE_CURRENT_BINARY_DIR}/docs/html"
	VERBATIM
)
