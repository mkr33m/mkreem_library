// verification-helper: PROBLEM https://atcoder.jp/contests/abc287/tasks/abc287_g
#include "../../../DataStructure/TopkSumStructure.hpp"

#include <iostream>
#include <utility>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n;
    std::cin >> n;
    std::vector<int> score(n), quota(n);
    for (int i = 0; i < n; ++i) std::cin >> score[i] >> quota[i];

    int q;
    std::cin >> q;
    struct Query { int type, x, y; };
    std::vector<Query> queries(q);
    std::vector<int> candidates = score;
    candidates.reserve(n + q);
    for (auto& [type, x, y] : queries) {
        std::cin >> type >> x;
        if (type != 3) std::cin >> y;
        if (type == 1) candidates.push_back(y);
    }

    CompressedTopkSum<int, long long> cards(std::move(candidates));
    for (int i = 0; i < n; ++i) cards.insert(score[i], quota[i]);
    for (const auto& [type, x, y] : queries) {
        if (type == 3) {
            std::cout << (cards.size() < x ? -1 : cards.sum_largest(x)) << '\n';
            continue;
        }
        const int i = x - 1;
        if (type == 1) {
            cards.erase(score[i], quota[i]);
            score[i] = y;
            cards.insert(score[i], quota[i]);
        } else {
            if (quota[i] < y) cards.insert(score[i], y - quota[i]);
            else cards.erase(score[i], quota[i] - y);
            quota[i] = y;
        }
    }
}
