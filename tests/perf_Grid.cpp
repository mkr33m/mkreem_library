// g++ -std=c++17 -O3 -DNDEBUG tests/perf_Grid.cpp -o grid
// 引数なしで愚直解と比較する。--bench は同一入力で各探索を 1 回ずつ計測する。
#include "../String/Grid.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <climits>
#include <cstdint>
#include <iostream>
#include <queue>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using G = Grid<char>;
using P = G::Coord;
using Dirs = std::array<P, 4>;

// 座標をキューに入れる BFS。最初に到達した親も比較する。
GridPaths<int> reference(const G& g, const std::vector<P>& starts, const Dirs& dirs) {
    GridPaths<int> r{g.height(), g.width(), {}, {}, {}};
    r.dist.assign(g.size(), INT_MAX);
    r.prev.assign(g.size(), -1);
    r.ways.assign(g.size(), 0);
    std::queue<P> q;
    for (auto [i, j] : starts) {
        int v = r.index(i, j);
        if (g(i, j) == '#' || r.dist[v] == 0) continue;
        r.dist[v] = 0;
        r.ways[v] = 1;
        q.emplace(i, j);
    }
    while (!q.empty()) {
        auto [i, j] = q.front();
        q.pop();
        int v = r.index(i, j);
        for (auto [di, dj] : dirs) {
            long long y = 1LL * i + di, x = 1LL * j + dj;
            if (!g.in_bounds(y, x) || g(y, x) == '#') continue;
            int u = r.index(y, x);
            if (r.dist[u] == INT_MAX) {
                r.dist[u] = r.dist[v] + 1;
                r.prev[u] = v;
                q.emplace(y, x);
            }
            if (r.dist[u] == r.dist[v] + 1) r.ways[u] += r.ways[v];
        }
    }
    return r;
}

void compare(const G& g, const std::vector<P>& starts, const Dirs& dirs, bool trace) {
    auto ref = reference(g, starts, dirs);
    if (!trace) ref.prev.clear();
    auto open = [&](int i, int j) { return g(i, j) == '.'; };
    auto b = g.bfs(starts, '#', dirs, trace);
    auto c = g.count_shortest_paths(starts, open, dirs, trace);
    if (b.dist != ref.dist || b.prev != ref.prev || !b.ways.empty() ||
        c.dist != ref.dist || c.prev != ref.prev || c.ways != ref.ways)
        throw std::runtime_error("BFS result mismatch");
}

void test_boundaries() {
    compare(G(0, 3), {}, G::dirs4, true);
    compare(G(3, 0), {}, G::dirs4, false);
    compare(G({"."}), {{0, 0}, {0, 0}}, G::dirs4, true);
    compare(G({"#"}), {{0, 0}}, G::dirs4, true);
    compare(G({"..#.."}), {{0, 0}, {0, 4}, {0, 2}}, G::dirs4, true);
    compare(G({".", ".", "#", ".", "."}), {{4, 0}}, G::dirs4, false);

    G g(3, 3, '.');
    const auto path = g.bfs({1, 1}, [](char c) { return c == '.'; }).path_to({0, 0});
    if (path != std::vector<P>{{1, 1}, {0, 1}, {0, 0}})
        throw std::runtime_error("unexpected predecessor");
    // 値が同じ別配列は、述語の呼び出し中に更新される可能性がある。
    auto dirs = G::dirs4;
    auto change_dirs = [&](int i, int j) {
        if (i == 0 && j == 1) dirs[1] = {0, 0};
        return true;
    };
    if (g.bfs({1, 1}, change_dirs, dirs).reachable(2, 1))
        throw std::runtime_error("ignored custom directions");

    if (G(5, 6, '.').count_shortest_paths<signed char>({0, 0}, '#').count(4, 5) != 126)
        throw std::runtime_error("incorrect path count");
    try {
        G(6, 6, '.').count_shortest_paths<signed char>({0, 0}, '#');
    } catch (const std::overflow_error&) {
        return;
    }
    throw std::runtime_error("missing overflow_error");
}

void test_random() {
    std::mt19937 rng(14717);
    for (int t = 0; t < 1000; ++t) {
        int h = 1 + rng() % 8, w = 1 + rng() % 9;
        G g(h, w, '.');
        for (int i = 0; i < h; ++i)
            for (int j = 0; j < w; ++j)
                if (rng() % 4 == 0) g(i, j) = '#';
        std::vector<P> starts;
        for (int k = 0; k < t % 6; ++k) starts.emplace_back(rng() % h, rng() % w);
        if (!starts.empty()) starts.push_back(starts.front());
        compare(g, starts, G::dirs4, t % 2);
        auto dirs = G::dirs4;
        std::shuffle(dirs.begin(), dirs.end(), rng);
        if (t % 3 == 0) dirs[1] = dirs[0];
        if (t % 5 == 0) dirs[2] = {INT_MIN, INT_MAX};
        compare(g, starts, dirs, t % 2);
    }
}

// 結果の検査は計測区間の外で行う。
template<class Search>
void measure(const char* name, Search search) {
    auto start = std::chrono::steady_clock::now();
    auto result = search();
    auto elapsed = std::chrono::steady_clock::now() - start;
    std::uint64_t sum = 0;
    int reached = 0;
    for (auto d : result.dist) {
        reached += d != result.inf;
        sum = sum * 31 + d;
    }
    for (int p : result.prev) sum = sum * 31 + p;
    for (auto count : result.ways) sum = sum * 31 + count;
    std::cout << name << ' ' << std::chrono::duration<double, std::milli>(elapsed).count()
              << " ms reached=" << reached << " sum=" << sum << '\n';
}

void benchmark() {
    G g(801, 801, '.');
    auto bfs = [&] { return g.bfs({0, 0}, '#', G::dirs4, false); };
    measure("open", bfs);
    measure("open-trace", [&] { return g.bfs({0, 0}, '#'); });
    std::vector<P> starts;
    for (int i = 0; i <= 800; i += 32)
        for (int j = 0; j <= 800; j += 32)
            starts.emplace_back(i, j);
    // 最寄りの始点まで高々 32 歩なので本数が long long に収まる。
    measure("count", [&] { return g.count_shortest_paths(starts, '#'); });
    std::mt19937 rng(8521);
    for (int i = 0; i < g.height(); ++i)
        for (int j = 0; j < g.width(); ++j)
            if (i + j > 1 && rng() % 8 == 0) g(i, j) = '#';
    measure("walls-1/8", bfs);
    measure("multi", [&] { return g.bfs(starts, '#', G::dirs4, false); });
    for (int i = 0; i < g.height(); ++i)
        for (int j = 0; j < g.width(); ++j)
            if (i + j > 1 && rng() % 7 == 0) g(i, j) = '#';
    measure("walls-1/4", bfs);
    measure("multi-trace", [&] { return g.bfs(starts, '#'); });
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--bench") benchmark();
    else {
        test_boundaries();
        test_random();
    }
}
