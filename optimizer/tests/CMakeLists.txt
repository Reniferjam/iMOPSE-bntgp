find_package(Catch2 3 QUIET)
if(NOT Catch2_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.5.2
    )
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
endif()

add_executable(imopse_tests
    BNTGP/TreeBuilders.hpp
    BNTGP/test_tree_evaluator.cpp
    BNTGP/test_tree_generation.cpp
    BNTGP/test_depth_limiter.cpp
    BNTGP/test_mutation_crossover.cpp
    BNTGP/test_cvrptw_decoder.cpp
    BNTGP/test_variation.cpp
    BNTGP/test_archive_selection.cpp
    BNTGP/test_config_reader.cpp
    CVRPTW/test_demo5_instance.cpp
)
target_link_libraries(imopse_tests PRIVATE imopse_core Catch2::Catch2WithMain)

get_filename_component(IMOPSE_CONFIG_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../configurations" ABSOLUTE)
target_compile_definitions(imopse_tests PRIVATE IMOPSE_CONFIG_DIR="${IMOPSE_CONFIG_PATH}")

include(Catch)
catch_discover_tests(imopse_tests)
