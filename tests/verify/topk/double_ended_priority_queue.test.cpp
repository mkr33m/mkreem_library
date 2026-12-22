// verification-helper: PROBLEM https://judge.yosupo.jp/problem/double_ended_priority_queue
#include "../../../DataStructure/TopkSumStructure.hpp"

#include <iostream>
#include <utility>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, q;
    std::cin >> n >> q;
    std::vector<int> initial(n);
    for (int& x : initial) std::cin >> x;
    std::vector<int> candidates = initial;
    candidates.reserve(n + q);
    std::vector<std::pair<int, int>> queries(q);
    for (auto& [type, x] : queries) {
        std::cin >> type;
        if (type == 0) {
            std::cin >> x;
            candidates.push_back(x);
        }
    }

    CompressedTopkSum<int, long long> values(std::move(candidates));
    for (int x : initial) values.insert(x);
    for (const auto& [type, x] : queries) {
        if (type == 0) {
            values.insert(x);
        } else {
            const int v = type == 1 ? values.kth_smallest(0) : values.kth_largest(0);
            std::cout << v << '\n';
            values.erase(v);
        }
    }
}
