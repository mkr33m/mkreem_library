#include "../String/Grid.hpp"
#include <cassert>
#include <climits>
#include <random>

int main() {
    using G = Grid<char>;
    using P = G::Coord;
    using V = std::vector<P>;
    G empty(0, 3);
    assert(empty.bfs(V{}, '#').dist.empty());
    assert(empty.components('#').size() == 0);
    G thin(3, 0);
    assert(thin.components('#').size() == 0);
    bool overflow = false;
    try { G(36, 36, '.').count_shortest_paths({0, 0}, '#'); }
    catch (const std::overflow_error&) { overflow = true; }
    assert(overflow);
    G ring({"...", ".#.", "..."});
    auto c = ring.components('#');
    assert(c.size() == 1 && c.info[0].perimeter == 16 && c.info[0].area == 8);
    assert(c.info[0].box.area() == 9 && c(1, 1) == -1);
    assert(ring.count_shortest_paths({0, 0}, '#').count(2, 2) == 2);
    assert(!ring.bfs({1, 1}, '#').reachable(0, 0));
    assert(ring.bfs({0, 0}, '#', V{{1, 1}, {0, 2}, {INT_MAX, INT_MIN}})(0, 2) == 1);
    auto big = ring.dijkstra({0, 0}, [](P, P) { return LLONG_MAX - 1; });
    assert(big(0, 1) == LLONG_MAX - 1 && !big.reachable(0, 2));
    assert(!ring.dijkstra<int>({0, 0}, [](P, P) { return 1LL << 32; }).reachable(0, 1));
    assert(!ring.dijkstra({0, 0}, [](P, P) { return ULLONG_MAX; }).reachable(0, 1));
    assert(ring.dijkstra<double>({0, 0}, [](P, P) { return 0.5; })(0, 2) == 1);
    auto none = ring.bfs({0, 0}, '#', G::dirs4, false);
    assert(none.prev.empty() && none.path_to({0, 1}).empty() && none(0, 1) == 1);
    G other({".#", "#."});
    assert(other.components('#').size() == 2 && other.components('#', true).size() == 1);
    assert(other.flood_fill({0, 0}, '.', true) == 0);
    assert(other.flood_fill({0, 0}, 'X', true) == 2 && other(1, 1) == 'X');

    std::mt19937 rng(1288238);
    for (int t = 0; t < 1200; ++t) {
        int h = 1 + rng() % 5, w = 1 + rng() % 5, n = h * w;
        G g(h, w, '.');
        for (int i = 0; i < h; ++i) for (int j = 0; j < w; ++j)
            if (rng() % 4 == 0) g(i, j) = '#';
        V starts;
        for (int k = 0; k < 5; ++k) {
            auto p = g.position(rng() % n);
            if (g(p.first, p.second) != '#') starts.push_back(p);
        }
        if (!starts.empty()) starts.push_back(starts[0]);
        bool diag = rng() % 2;
        V ds(G::dirs8.begin(), G::dirs8.begin() + (diag ? 8 : 4));
        auto open = [&](int i, int j) { return g(i, j) != '#'; };
        auto weighted = [&](P u, P v) {
            if (!open(v.first, v.second)) return -1;
            return (u.first + 2 * u.second + 3 * v.first + v.second + t) % 7;
        };
        auto binary = [&](P u, P v) { return weighted(u, v) % 2; };
        auto paths = g.count_shortest_paths<int>(starts, open, ds);
        auto ordinary = g.bfs(starts, '#', ds);
        auto bits = g.bfs01(starts, binary, ds);
        auto dijkstra = g.dijkstra(starts, weighted, ds);
        auto comp = g.components([](char x) { return x == '.'; }, diag);
        assert(paths.dist == ordinary.dist);
        std::vector<int> size(comp.size()), perimeter(comp.size());
        std::vector<GridRect> boxes(comp.size(), {h, 0, w, 0});
        for (int mode = 0; mode < 3; ++mode) {
            const int inf = 1000000;
            std::vector<std::vector<int>> d(n, std::vector<int>(n, inf));
            auto weight = [&](P u, P v) {
                return mode == 0 ? 1 : mode == 1 ? binary(u, v) : weighted(u, v);
            };
            for (int i = 0; i < n; ++i) {
                auto u = g.position(i);
                d[i][i] = 0;
                if (!open(u.first, u.second)) continue;
                for (int j = 0; j < n; ++j) {
                    auto v = g.position(j);
                    if (i == j || !open(v.first, v.second)) continue;
                    if ((diag ? G::chebyshev_distance(u, v) : G::manhattan_distance(u, v)) == 1)
                        d[i][j] = weight(u, v);
                }
            }
            for (int k = 0; k < n; ++k) for (int i = 0; i < n; ++i)
                for (int j = 0; j < n; ++j) d[i][j] = std::min(d[i][j], d[i][k] + d[k][j]);
            std::vector<int> best(n, inf), count(n);
            for (auto [i, j] : starts) for (int v = 0; v < n; ++v)
                best[v] = std::min(best[v], d[i * w + j][v]);
            if (!mode) for (int level = 0; level < n; ++level)
                for (int v = 0; v < n; ++v) if (best[v] == level) {
                    if (!level) count[v] = 1;
                    else for (int u = 0; u < n; ++u)
                        if (best[u] == level - 1 && d[u][v] == 1) count[v] += count[u];
                }
            for (int v = 0; v < n; ++v) {
                auto p = g.position(v);
                auto [i, j] = p;
                auto check = [&](const auto& res) {
                    assert(res.reachable(i, j) == (best[v] < inf));
                    auto path = res.path_to(p);
                    if (best[v] == inf) { assert(path.empty()); return; }
                    assert(res(i, j) == best[v] && !path.empty() && path.back() == p);
                    assert(std::find(starts.begin(), starts.end(), path.front()) != starts.end());
                    int cost = 0;
                    for (std::size_t k = 1; k < path.size(); ++k) {
                        auto x = path[k - 1], y = path[k];
                        assert((diag ? G::chebyshev_distance(x, y) : G::manhattan_distance(x, y)) == 1);
                        assert(open(y.first, y.second));
                        cost += weight(x, y);
                    }
                    assert(cost == best[v]);
                };
                if (mode == 2) { check(dijkstra); continue; }
                if (mode == 1) { check(bits); continue; }
                check(paths);
                assert(count[v] == paths.count(i, j));
                if (!open(i, j)) { assert(comp(i, j) == -1); continue; }
                int a = comp(i, j);
                ++size[a];
                for (auto [di, dj] : G::dirs4)
                    perimeter[a] += !g.in_bounds(i + di, j + dj) || !open(i + di, j + dj);
                auto& b = boxes[a];
                b.top = std::min(b.top, i); b.bottom = std::max(b.bottom, i + 1);
                b.left = std::min(b.left, j); b.right = std::max(b.right, j + 1);
                for (int u = 0; u < n; ++u) assert((comp.label[u] == a) == (d[u][v] < inf));
            }
        }
        for (int k = 0; k < comp.size(); ++k) {
            const auto& r = comp.info[k];
            auto box = boxes[k];
            assert(size[k] == r.area && perimeter[k] == r.perimeter);
            assert(box.top == r.box.top && box.bottom == r.box.bottom);
            assert(box.left == r.box.left && box.right == r.box.right);
        }
        if (!starts.empty()) {
            int id = comp(starts[0].first, starts[0].second);
            assert(g.flood_fill(starts[0], 'x', diag) == size[id]);
            for (int i = 0; i < n; ++i) assert((g(i / w, i % w) == 'x') == (comp.label[i] == id));
        }
    }
}
