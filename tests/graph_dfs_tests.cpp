#include "graph_dfs.hpp"

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct TestCase {
    std::string_view name;
    std::function<void()> run;
};

void assert_equal(
    const std::vector<std::size_t>& actual,
    const std::vector<std::size_t>& expected,
    const std::string& test_name
) {
    if (actual == expected) {
        return;
    }

    std::ostringstream message;
    message << test_name << " failed. Expected: [";
    for (std::size_t i = 0; i < expected.size(); ++i) {
        if (i != 0) {
            message << ", ";
        }
        message << expected[i];
    }
    message << "], actual: [";
    for (std::size_t i = 0; i < actual.size(); ++i) {
        if (i != 0) {
            message << ", ";
        }
        message << actual[i];
    }
    message << "]";

    throw std::runtime_error(message.str());
}

void assert_true(bool value, const std::string& test_name, const std::string& message) {
    if (!value) {
        throw std::runtime_error(test_name + " failed. " + message);
    }
}

void test_linear_graph() {
    coop::Graph graph(4);
    graph.add_edge(0, 1);
    graph.add_edge(1, 2);
    graph.add_edge(2, 3);

    const auto order = coop::cooperative_depth_first_search(graph, 0);
    assert_equal(order, {0, 1, 2, 3}, "test_linear_graph");
}

void test_branching_graph_preserves_adjacency_order() {
    coop::Graph graph(5);
    graph.add_edge(0, 1);
    graph.add_edge(0, 2);
    graph.add_edge(1, 3);
    graph.add_edge(2, 4);

    const auto order = coop::cooperative_depth_first_search(graph, 0);
    assert_equal(order, {0, 1, 3, 2, 4}, "test_branching_graph_preserves_adjacency_order");
}

void test_cycle_is_visited_once() {
    coop::Graph graph(4);
    graph.add_edge(0, 1);
    graph.add_edge(1, 2);
    graph.add_edge(2, 0);
    graph.add_edge(2, 3);

    const auto order = coop::cooperative_depth_first_search(graph, 0);
    assert_equal(order, {0, 1, 2, 3}, "test_cycle_is_visited_once");
}

void test_parallel_tasks_share_visited_state() {
    coop::Graph graph(5);
    graph.add_edge(0, 1);
    graph.add_edge(1, 2);
    graph.add_edge(3, 4);

    coop::TraversalState state(graph.vertex_count());
    coop::Scheduler scheduler;

    scheduler.schedule(coop::depth_first_search_task(graph, 0, state, scheduler));
    scheduler.schedule(coop::depth_first_search_task(graph, 3, state, scheduler));
    scheduler.run();

    assert_equal(state.order, {0, 3, 1, 4, 2}, "test_parallel_tasks_share_visited_state");
}

void test_out_of_range_start_vertex_throws() {
    coop::Graph graph(2);
    bool thrown = false;

    try {
        static_cast<void>(coop::cooperative_depth_first_search(graph, 3));
    } catch (const std::out_of_range&) {
        thrown = true;
    }

    assert_true(thrown, "test_out_of_range_start_vertex_throws", "Expected std::out_of_range.");
}

const std::vector<TestCase>& test_cases() {
    static const std::vector<TestCase> cases = {
        {"test_linear_graph", test_linear_graph},
        {"test_branching_graph_preserves_adjacency_order", test_branching_graph_preserves_adjacency_order},
        {"test_cycle_is_visited_once", test_cycle_is_visited_once},
        {"test_parallel_tasks_share_visited_state", test_parallel_tasks_share_visited_state},
        {"test_out_of_range_start_vertex_throws", test_out_of_range_start_vertex_throws},
    };
    return cases;
}

const TestCase* find_test_case(std::string_view name) {
    const auto& cases = test_cases();
    const auto it = std::find_if(cases.begin(), cases.end(), [name](const TestCase& test_case) {
        return test_case.name == name;
    });

    if (it == cases.end()) {
        return nullptr;
    }

    return &(*it);
}

int run_test_case(const TestCase& test_case) {
    try {
        test_case.run();
        std::cout << "[PASS] " << test_case.name << "\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& exception) {
        std::cerr << "[FAIL] " << test_case.name << ": " << exception.what() << "\n";
        return EXIT_FAILURE;
    }
}

int run_all_test_cases() {
    std::size_t passed = 0;

    for (const auto& test_case : test_cases()) {
        if (run_test_case(test_case) != EXIT_SUCCESS) {
            return EXIT_FAILURE;
        }
        ++passed;
    }

    std::cout << "Passed " << passed << " of " << test_cases().size() << " tests.\n";
    return EXIT_SUCCESS;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        return run_all_test_cases();
    }

    const std::string_view requested_test = argv[1];
    const TestCase* test_case = find_test_case(requested_test);
    if (test_case == nullptr) {
        std::cerr << "Unknown test case: " << requested_test << "\n";
        return EXIT_FAILURE;
    }

    return run_test_case(*test_case);
}
