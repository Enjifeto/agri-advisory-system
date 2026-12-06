#include "agri/learning/dsa_examples.hpp"

#include <iostream>
#include <memory>
#include <vector>

int main() {
    using namespace agri::learning;
    const auto fixed = fixed_array_example();
    auto dynamic = dynamic_array_example();
    dynamic.push_back(6);
    std::cout << "Fixed array size=" << fixed.size()
              << "; vector size after append=" << dynamic.size() << '\n';

    const std::vector<int> unsorted{7, 2, 5, 2, 9};
    std::cout << "Linear search for 5: "
              << linear_search(unsorted, 5).value_or(unsorted.size()) << '\n';
    const std::vector<int> sorted{2, 2, 5, 7, 9};
    std::cout << "Binary search for 5 in sorted input: "
              << binary_search_sorted(sorted, 5).value_or(sorted.size()) << '\n';
    auto to_sort = unsorted;
    insertion_sort(to_sort);
    std::cout << "Insertion sort result:";
    for (const int value : to_sort) std::cout << ' ' << value;
    std::cout << "\nStack pop order:";
    for (const int value : stack_pop_order({1, 2, 3})) std::cout << ' ' << value;
    std::cout << "\nQueue service order:";
    for (const int value : queue_service_order({1, 2, 3})) std::cout << ' ' << value;

    TreeNode root(1);
    root.children.push_back(std::make_unique<TreeNode>(2));
    root.children.push_back(std::make_unique<TreeNode>(3));
    root.children[0]->children.push_back(std::make_unique<TreeNode>(4));
    std::cout << "\nTree DFS:";
    for (const int value : tree_depth_first(&root)) std::cout << ' ' << value;
    std::cout << "\nTree BFS:";
    for (const int value : tree_breadth_first(&root)) std::cout << ' ' << value;

    const Graph graph{{1, 2}, {0, 3}, {0, 3}, {1, 2}};
    std::cout << "\nGraph DFS:";
    for (const auto value : graph_depth_first(graph, 0)) std::cout << ' ' << value;
    std::cout << "\nGraph BFS:";
    for (const auto value : graph_breadth_first(graph, 0)) std::cout << ' ' << value;
    std::cout << '\n';
    return 0;
}
