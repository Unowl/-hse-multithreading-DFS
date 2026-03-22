#include "graph_dfs.hpp"

#include <string>

namespace coop {

namespace {

struct Frame {
    std::size_t vertex;
    std::size_t next_neighbor_index;
    bool entered;
};

}  // namespace

Graph::Graph(std::size_t vertex_count) : adjacency_(vertex_count) {}

void Graph::add_edge(std::size_t from, std::size_t to) {
    validate_vertex(from);
    validate_vertex(to);
    adjacency_[from].push_back(to);
}

std::size_t Graph::vertex_count() const noexcept {
    return adjacency_.size();
}

const std::vector<std::size_t>& Graph::neighbors(std::size_t vertex) const {
    validate_vertex(vertex);
    return adjacency_[vertex];
}

void Graph::validate_vertex(std::size_t vertex) const {
    if (vertex >= adjacency_.size()) {
        throw std::out_of_range("Vertex " + std::to_string(vertex) + " is out of range");
    }
}

Scheduler::Task::Task(handle_type handle) noexcept : handle_(handle) {}

Scheduler::Task::Task(Task&& other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {}

Scheduler::Task& Scheduler::Task::operator=(Task&& other) noexcept {
    if (this != &other) {
        if (handle_ != nullptr) {
            handle_.destroy();
        }
        handle_ = std::exchange(other.handle_, nullptr);
    }
    return *this;
}

Scheduler::Task::~Task() {
    if (handle_ != nullptr) {
        handle_.destroy();
    }
}

Scheduler::Task::handle_type Scheduler::Task::release() noexcept {
    return std::exchange(handle_, nullptr);
}

Scheduler::Task Scheduler::Task::promise_type::get_return_object() noexcept {
    return Task{handle_type::from_promise(*this)};
}

std::suspend_always Scheduler::Task::promise_type::initial_suspend() const noexcept {
    return {};
}

std::suspend_always Scheduler::Task::promise_type::final_suspend() const noexcept {
    return {};
}

void Scheduler::Task::promise_type::return_void() const noexcept {}

void Scheduler::Task::promise_type::unhandled_exception() {
    throw;
}

Scheduler::YieldAwaitable::YieldAwaitable(Scheduler& scheduler) noexcept : scheduler_(scheduler) {}

bool Scheduler::YieldAwaitable::await_ready() const noexcept {
    return false;
}

void Scheduler::YieldAwaitable::await_suspend(std::coroutine_handle<> handle) const noexcept {
    scheduler_.requeue(handle);
}

void Scheduler::YieldAwaitable::await_resume() const noexcept {}

void Scheduler::schedule(Task task) {
    auto handle = task.release();
    if (handle != nullptr) {
        queue_.push_back(handle);
    }
}

void Scheduler::run() {
    while (!queue_.empty()) {
        auto handle = queue_.front();
        queue_.pop_front();

        if (handle.done()) {
            handle.destroy();
            continue;
        }

        handle.resume();

        if (handle.done()) {
            handle.destroy();
        }
    }
}

Scheduler::YieldAwaitable Scheduler::yield() noexcept {
    return YieldAwaitable{*this};
}

void Scheduler::requeue(std::coroutine_handle<> handle) {
    queue_.push_back(handle);
}

TraversalState::TraversalState(std::size_t vertex_count) : visited(vertex_count, false) {}

Scheduler::Task depth_first_search_task(
    const Graph& graph,
    std::size_t start_vertex,
    TraversalState& state,
    Scheduler& scheduler
) {
    if (start_vertex >= graph.vertex_count()) {
        throw std::out_of_range("Start vertex is out of range");
    }

    std::vector<Frame> stack;
    stack.push_back(Frame{start_vertex, 0U, false});

    while (!stack.empty()) {
        auto& frame = stack.back();

        if (!frame.entered) {
            frame.entered = true;

            if (state.visited[frame.vertex]) {
                stack.pop_back();
                co_await scheduler.yield();
                continue;
            }

            state.visited[frame.vertex] = true;
            state.order.push_back(frame.vertex);
            co_await scheduler.yield();
            continue;
        }

        const auto& adjacency = graph.neighbors(frame.vertex);
        if (frame.next_neighbor_index >= adjacency.size()) {
            stack.pop_back();
            co_await scheduler.yield();
            continue;
        }

        const auto next_vertex = adjacency[frame.next_neighbor_index];
        ++frame.next_neighbor_index;

        if (!state.visited[next_vertex]) {
            stack.push_back(Frame{next_vertex, 0U, false});
        }

        co_await scheduler.yield();
    }
}

std::vector<std::size_t> cooperative_depth_first_search(
    const Graph& graph,
    std::size_t start_vertex
) {
    TraversalState state(graph.vertex_count());
    Scheduler scheduler;
    scheduler.schedule(depth_first_search_task(graph, start_vertex, state, scheduler));
    scheduler.run();
    return state.order;
}

}  // namespace coop
