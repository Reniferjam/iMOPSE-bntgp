cmake_minimum_required(VERSION 3.16)
project(iMOPSE)

set(CMAKE_CXX_STANDARD 17)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(IMOPSE_BUILD_TESTS "Build the Catch2 unit tests" OFF)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.h" "src/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "src/main\\.cpp$")

add_library(imopse_core STATIC ${SOURCES})
target_include_directories(imopse_core PUBLIC src)

add_executable(imopse src/main.cpp)
target_link_libraries(imopse PRIVATE imopse_core)

include(CheckIPOSupported)
check_ipo_supported(RESULT IMOPSE_IPO_SUPPORTED OUTPUT IMOPSE_IPO_OUTPUT LANGUAGES CXX)
if(IMOPSE_IPO_SUPPORTED)
    set_property(TARGET imopse_core PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
    set_property(TARGET imopse PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()

if(IMOPSE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
