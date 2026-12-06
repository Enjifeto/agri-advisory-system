#pragma once

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace agri::learning {

std::array<int, 5> fixed_array_example();
std::vector<int> dynamic_array_example();

std::optional<std::size_t> linear_search(const std::vector<int>& values, int target);
// Requires sorted ascending input; throws std::invalid_argument otherwise.
std::optional<std::size_t> binary_search_sorted(
    const std::vector<int>& values, int target);
void insertion_sort(std::vector<int>& values);

// Educational order demonstrations using standard-library adaptors.
std::vector<int> stack_pop_order(const std::vector<int>& pushed_values);
std::vector<int> queue_service_order(const std::vector<int>& queued_values);

struct TreeNode {
    explicit TreeNode(int node_value) : value(node_value) {}
    int value;
    std::vector<std::unique_ptr<TreeNode>> children;
};

std::vector<int> tree_depth_first(const TreeNode* root);
std::vector<int> tree_breadth_first(const TreeNode* root);

using Graph = std::vector<std::vector<std::size_t>>;  // adjacency list
std::vector<std::size_t> graph_depth_first(const Graph& graph, std::size_t start);
std::vector<std::size_t> graph_breadth_first(const Graph& graph, std::size_t start);

}  // namespace agri::learning
