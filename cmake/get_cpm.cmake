if(COMMAND CPMAddPackage)
	return()
endif()

set(CPM_USE_LOCAL_PACKAGES OFF)
# Storage location
if(NOT CPM_SOURCE_CACHE)
	set(CPM_SOURCE_CACHE ${PROJECT_SOURCE_DIR}/third_party)
endif()

# Set download location
if(NOT CPM_DOWNLOAD_LOCATION)
	set(CPM_DOWNLOAD_LOCATION "${CPM_SOURCE_CACHE}/cpm/CPM.cmake")
endif()

# Expand relative path. This is important if the provided path contains a tilde (~)
get_filename_component(CPM_DOWNLOAD_LOCATION ${CPM_DOWNLOAD_LOCATION} ABSOLUTE)
if(NOT EXISTS ${CPM_DOWNLOAD_LOCATION})
	message(STATUS "Downloading CPM.cmake to ${CPM_DOWNLOAD_LOCATION}")
	file(DOWNLOAD https://github.com/cpm-cmake/CPM.cmake/releases/latest/download/CPM.cmake ${CPM_DOWNLOAD_LOCATION})
endif()
include(${CPM_DOWNLOAD_LOCATION})
