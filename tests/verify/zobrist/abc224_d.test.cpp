// verification-helper: PROBLEM https://atcoder.jp/contests/abc224/tasks/abc224_d
#include <iostream>
#include <queue>
#include <unordered_set>
#include <vector>
#include "../../../Others/DynamicZobristHash.hpp"

int main() {
    int m;
    std::cin >> m;
    std::vector<int> adj[9];
    while (m--) {
        int u, v;
        std::cin >> u >> v;
        adj[u - 1].push_back(v - 1);
        adj[v - 1].push_back(u - 1);
    }
    std::vector<int> a(9);
    int blank = 36;
    for (int i = 1; i <= 8; ++i) {
        int p;
        std::cin >> p;
        a[p - 1] = i;
        blank -= p - 1;
    }
    auto ctx = ZobristContext<int>::dense(9, 224);
    using Board = ZobristBoard<int>;
    const auto goal = Board(ctx, {1, 2, 3, 4, 5, 6, 7, 8, 0}).hash();
    struct State {
        Board board;
        int pos, dist;
    };
    std::queue<State> q;
    q.push({Board(ctx, a), blank, 0});
    std::unordered_set<Board::hash_type> seen{q.front().board.hash()};
    while (!q.empty()) {
        auto [board, pos, dist] = std::move(q.front());
        q.pop();
        if (board.hash() == goal) {
            std::cout << dist << '\n';
            return 0;
        }
        for (int v : adj[pos]) {
            if (!seen.insert(board.preview_swap(pos, v)).second) continue;
            board.swap_positions(pos, v);
            q.push({board, v, dist + 1});
            board.swap_positions(pos, v);
        }
    }
    std::cout << -1 << '\n';
}
