cmake_minimum_required(VERSION 3.20)

project(cooperative_dfs LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(cooperative_dfs
    src/graph_dfs.cpp
)

target_include_directories(cooperative_dfs
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(cooperative_dfs
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

add_executable(cooperative_dfs_tests
    tests/graph_dfs_tests.cpp
)

target_link_libraries(cooperative_dfs_tests
    PRIVATE
        cooperative_dfs
)

enable_testing()

set(COOPERATIVE_DFS_TEST_CASES
    test_linear_graph
    test_branching_graph_preserves_adjacency_order
    test_cycle_is_visited_once
    test_parallel_tasks_share_visited_state
    test_out_of_range_start_vertex_throws
)

foreach(test_case IN LISTS COOPERATIVE_DFS_TEST_CASES)
    add_test(
        NAME ${test_case}
        COMMAND cooperative_dfs_tests ${test_case}
    )
endforeach()
