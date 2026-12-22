# C++26 with MSVC (presets msvc-x64-*-cpp26 and CI). CMake (4.5) knows no option of MSVC for CMAKE_CXX_STANDARD=26 and
# stops in project(), so the project is configured with CMAKE_CXX_STANDARD=23 and this file, which is included after
# project() and changes the option of C++23 to the newest standard: -DCMAKE_PROJECT_pcre2cpp_INCLUDE=cmake/msvc_cxx26.cmake
include_guard(GLOBAL)

set(CMAKE_CXX23_STANDARD_COMPILE_OPTION "-std:c++latest")
set(CMAKE_CXX23_EXTENSION_COMPILE_OPTION "-std:c++latest")
