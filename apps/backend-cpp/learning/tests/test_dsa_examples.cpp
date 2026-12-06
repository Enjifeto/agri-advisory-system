#include "agri/learning/dsa_examples.hpp"

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
int failures = 0;
void check(bool condition, const std::string& message) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}
void rejects(const std::function<void()>& action, const std::string& message) {
    try { action(); check(false, message); }
    catch (const std::invalid_argument&) { check(true, message); }
}

void test_arrays_search_and_sort() {
    using namespace agri::learning;
    const auto fixed = fixed_array_example();
    check(fixed.size() == 5 && fixed[0] == 4, "fixed array has fixed capacity and indexed access");
    auto dynamic = dynamic_array_example();
    dynamic.push_back(6);
    check(dynamic.size() == 6, "vector grows dynamically");
    check(!linear_search({}, 1), "linear search handles empty input");
    check(linear_search({3, 2, 3}, 3) == 0, "linear search returns first duplicate");
    check(!linear_search({1, 2}, 9), "linear search handles missing value");
    check(!binary_search_sorted({}, 1), "binary search handles empty input");
    check(binary_search_sorted({1, 2, 2, 4}, 2) == 1, "binary search returns first duplicate");
    check(!binary_search_sorted({1, 2, 4}, 3), "binary search handles missing value");
    rejects([] { binary_search_sorted({3, 1, 2}, 2); }, "binary search rejects unsorted input");
    std::vector<int> values{4, 1, 3, 1, 2};
    insertion_sort(values);
    check(values == std::vector<int>({1, 1, 2, 3, 4}), "insertion sort handles duplicates");
    insertion_sort(values);
    check(values == std::vector<int>({1, 1, 2, 3, 4}), "insertion sort handles sorted input");
    std::vector<int> empty;
    insertion_sort(empty);
    check(empty.empty(), "insertion sort handles empty input");
    std::vector<int> reverse{5, 4, 3, 2, 1};
    insertion_sort(reverse);
    check(reverse == std::vector<int>({1, 2, 3, 4, 5}), "insertion sort handles reverse order");
}

void test_stack_queue() {
    using namespace agri::learning;
    check(stack_pop_order({}) == std::vector<int>{}, "empty stack order");
    check(stack_pop_order({1, 2, 3}) == std::vector<int>({3, 2, 1}), "stack is LIFO");
    check(stack_pop_order({2, 2, 1}) == std::vector<int>({1, 2, 2}), "stack preserves duplicate values");
    check(queue_service_order({}) == std::vector<int>{}, "empty queue order");
    check(queue_service_order({1, 2, 3}) == std::vector<int>({1, 2, 3}), "queue is FIFO");
    check(queue_service_order({2, 2, 1}) == std::vector<int>({2, 2, 1}), "queue preserves duplicate values");
}

void test_tree_and_graph_traversals() {
    using namespace agri::learning;
    check(tree_depth_first(nullptr).empty(), "DFS tree handles empty tree");
    check(tree_breadth_first(nullptr).empty(), "BFS tree handles empty tree");
    TreeNode root(1);
    root.children.push_back(std::make_unique<TreeNode>(2));
    root.children.push_back(std::make_unique<TreeNode>(3));
    root.children[0]->children.push_back(std::make_unique<TreeNode>(4));
    check(tree_depth_first(&root) == std::vector<int>({1, 2, 4, 3}), "tree DFS preorder");
    check(tree_breadth_first(&root) == std::vector<int>({1, 2, 3, 4}), "tree BFS by levels");

    const Graph graph{{1, 2}, {0, 3}, {0, 3}, {1, 2}, {}};
    check(graph_depth_first(graph, 0) == std::vector<std::size_t>({0, 1, 3, 2}),
          "graph DFS handles cycles deterministically");
    check(graph_breadth_first(graph, 0) == std::vector<std::size_t>({0, 1, 2, 3}),
          "graph BFS visits by distance");
    check(graph_breadth_first(graph, 4) == std::vector<std::size_t>({4}),
          "graph traversal handles disconnected vertex");
    rejects([] { graph_breadth_first({}, 0); }, "graph rejects invalid start");
    rejects([] { graph_depth_first({{2}, {}}, 0); }, "graph validates neighbor bounds");
}
}  // namespace

int main() {
    test_arrays_search_and_sort();
    test_stack_queue();
    test_tree_and_graph_traversals();
    if (failures != 0) {
        std::cerr << failures << " DSA test(s) failed.\n";
        return 1;
    }
    std::cout << "DSA learning tests passed.\n";
    return 0;
}
