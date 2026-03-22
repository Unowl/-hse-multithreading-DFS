#pragma once

#include <coroutine>
#include <cstddef>
#include <deque>
#include <stdexcept>
#include <utility>
#include <vector>

namespace coop {

class Graph {
public:
    explicit Graph(std::size_t vertex_count);

    void add_edge(std::size_t from, std::size_t to);

    [[nodiscard]] std::size_t vertex_count() const noexcept;
    [[nodiscard]] const std::vector<std::size_t>& neighbors(std::size_t vertex) const;

private:
    void validate_vertex(std::size_t vertex) const;

    std::vector<std::vector<std::size_t>> adjacency_;
};

class Scheduler {
public:
    class Task {
    public:
        struct promise_type {
            Task get_return_object() noexcept;
            std::suspend_always initial_suspend() const noexcept;
            std::suspend_always final_suspend() const noexcept;
            void return_void() const noexcept;
            void unhandled_exception();
        };

        using handle_type = std::coroutine_handle<promise_type>;

        explicit Task(handle_type handle = nullptr) noexcept;
        Task(const Task&) = delete;
        Task& operator=(const Task&) = delete;
        Task(Task&& other) noexcept;
        Task& operator=(Task&& other) noexcept;
        ~Task();

        [[nodiscard]] handle_type release() noexcept;

    private:
        handle_type handle_;
    };

    class YieldAwaitable {
    public:
        explicit YieldAwaitable(Scheduler& scheduler) noexcept;

        [[nodiscard]] bool await_ready() const noexcept;
        void await_suspend(std::coroutine_handle<> handle) const noexcept;
        void await_resume() const noexcept;

    private:
        Scheduler& scheduler_;
    };

    void schedule(Task task);
    void run();

    [[nodiscard]] YieldAwaitable yield() noexcept;

private:
    void requeue(std::coroutine_handle<> handle);

    std::deque<std::coroutine_handle<>> queue_;

    friend class YieldAwaitable;
};

struct TraversalState {
    explicit TraversalState(std::size_t vertex_count);

    std::vector<bool> visited;
    std::vector<std::size_t> order;
};

Scheduler::Task depth_first_search_task(
    const Graph& graph,
    std::size_t start_vertex,
    TraversalState& state,
    Scheduler& scheduler
);

std::vector<std::size_t> cooperative_depth_first_search(
    const Graph& graph,
    std::size_t start_vertex
);

}  // namespace coop
