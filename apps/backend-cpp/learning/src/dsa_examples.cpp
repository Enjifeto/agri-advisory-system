#include "agri/learning/dsa_examples.hpp"

#include <algorithm>
#include <queue>
#include <stack>
#include <stdexcept>

namespace agri::learning {

std::array<int, 5> fixed_array_example() {
    return {4, 1, 3, 1, 2};
}

std::vector<int> dynamic_array_example() {
    return {4, 1, 3, 1, 2};
}

std::optional<std::size_t> linear_search(const std::vector<int>& values, int target) {
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (values[i] == target) {
            return i;
        }
    }
    return std::nullopt;
}

std::optional<std::size_t> binary_search_sorted(
    const std::vector<int>& values, int target) {
    if (!std::is_sorted(values.begin(), values.end())) {
        throw std::invalid_argument("Binary search requires ascending sorted input.");
    }
    const auto found = std::lower_bound(values.begin(), values.end(), target);
    if (found == values.end() || *found != target) {
        return std::nullopt;
    }
    return static_cast<std::size_t>(found - values.begin());
}

void insertion_sort(std::vector<int>& values) {
    for (std::size_t i = 1; i < values.size(); ++i) {
        const int key = values[i];
        std::size_t position = i;
        while (position > 0 && values[position - 1] > key) {
            values[position] = values[position - 1];
            --position;
        }
        values[position] = key;
    }
}

std::vector<int> stack_pop_order(const std::vector<int>& pushed_values) {
    std::stack<int> values;
    for (const int value : pushed_values) {
        values.push(value);
    }
    std::vector<int> popped;
    popped.reserve(pushed_values.size());
    while (!values.empty()) {
        popped.push_back(values.top());
        values.pop();
    }
    return popped;
}

std::vector<int> queue_service_order(const std::vector<int>& queued_values) {
    std::queue<int> values;
    for (const int value : queued_values) {
        values.push(value);
    }
    std::vector<int> served;
    served.reserve(queued_values.size());
    while (!values.empty()) {
        served.push_back(values.front());
        values.pop();
    }
    return served;
}

std::vector<int> tree_depth_first(const TreeNode* root) {
    if (root == nullptr) {
        return {};
    }
    std::vector<int> result{root->value};
    for (const auto& child : root->children) {
        const auto child_result = tree_depth_first(child.get());
        result.insert(result.end(), child_result.begin(), child_result.end());
    }
    return result;
}

std::vector<int> tree_breadth_first(const TreeNode* root) {
    if (root == nullptr) {
        return {};
    }
    std::queue<const TreeNode*> pending;
    pending.push(root);
    std::vector<int> result;
    while (!pending.empty()) {
        const TreeNode* current = pending.front();
        pending.pop();
        result.push_back(current->value);
        for (const auto& child : current->children) {
            pending.push(child.get());
        }
    }
    return result;
}

namespace {
void validate_graph(const Graph& graph, std::size_t start) {
    if (start >= graph.size()) {
        throw std::invalid_argument("Graph start vertex is out of range.");
    }
    for (const auto& neighbors : graph) {
        for (const std::size_t neighbor : neighbors) {
            if (neighbor >= graph.size()) {
                throw std::invalid_argument("Graph edge references an unknown vertex.");
            }
        }
    }
}
}  // namespace

std::vector<std::size_t> graph_depth_first(const Graph& graph, std::size_t start) {
    validate_graph(graph, start);
    std::vector<bool> visited(graph.size(), false);
    std::vector<std::size_t> stack{start};
    std::vector<std::size_t> result;
    while (!stack.empty()) {
        const std::size_t vertex = stack.back();
        stack.pop_back();
        if (visited[vertex]) {
            continue;
        }
        visited[vertex] = true;
        result.push_back(vertex);
        for (auto it = graph[vertex].rbegin(); it != graph[vertex].rend(); ++it) {
            if (!visited[*it]) {
                stack.push_back(*it);
            }
        }
    }
    return result;
}

std::vector<std::size_t> graph_breadth_first(const Graph& graph, std::size_t start) {
    validate_graph(graph, start);
    std::vector<bool> visited(graph.size(), false);
    std::queue<std::size_t> pending;
    std::vector<std::size_t> result;
    visited[start] = true;
    pending.push(start);
    while (!pending.empty()) {
        const std::size_t vertex = pending.front();
        pending.pop();
        result.push_back(vertex);
        for (const std::size_t neighbor : graph[vertex]) {
            if (!visited[neighbor]) {
                visited[neighbor] = true;
                pending.push(neighbor);
            }
        }
    }
    return result;
}

}  // namespace agri::learning
