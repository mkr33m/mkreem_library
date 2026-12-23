// verification-helper: PROBLEM https://atcoder.jp/contests/abc383/tasks/abc383_c
#include <algorithm>
#include <iostream>
#include <vector>
#include "../../../String/Grid.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int h, w, d;
    std::cin >> h >> w >> d;
    Grid<char> g(h, w);
    g.read();
    auto result = g.bfs(g.find_all('H'), '#', g.dirs4, false);
    int answer = 0;
    for (int x : result.dist) answer += x <= d;
    std::cout << answer << '\n';
}
