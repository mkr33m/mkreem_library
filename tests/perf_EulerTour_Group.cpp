// g++ -std=c++17 -O3 -DNDEBUG tests/perf_EulerTour_Group.cpp -o group
// ./group          非可換な積を親をたどる愚直解と比較
// ./group --bench [N Q]  構築・逆順積の準備と各操作を別々に計測
#include "../Graph/EulerTour_Group.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
// x -> a*x+b (a = ±1)。辺重みからの明示的な変換も検査する。
struct F {
    int a, b;
    explicit F(int w) : a(w % 2 ? -1 : 1), b(w) {}
    F(int a, int b) : a(a), b(b) {}
};
F compose(F x, F y) { return {y.a * x.a, y.a * x.b + y.b}; }
F identity() { return {1, 0}; }
F inverse(F x) { return {x.a, -x.a * x.b}; }
void check(F x, F y) {
    if (x.a != y.a || x.b != y.b) throw std::logic_error("EulerTour_Group mismatch");
}

using Tour = EulerTour_Group<F, compose, identity, inverse>;

void without_build() {
    // どちらの重みにも加算がない。Tree::build() を呼ぶとコンパイルできない。
    struct Weight {
        int value;
        explicit Weight(int x) : value(x) {}
        bool operator!=(int x) const { return value != x; }
    };
    struct Cost : Weight {
        using Weight::Weight;
        explicit operator F() const { return F(value); }
    };
    static_assert(std::is_constructible_v<F, const Cost&>);
    static_assert(!std::is_constructible_v<F, const Weight&>);

    // 根は 3。辺 ID 順と DFS 順を変え、親に向けて追加した辺も含める。
    Tree<Cost> raw(6, 3);
    raw.add_edge(1, 0, Cost(2));
    raw.add_edge(3, 4, Cost(1));
    raw.add_edge(3, 0, Cost(4));
    raw.add_edge(2, 3, Cost(7));
    raw.add_edge(4, 5, Cost(3));
    Tour tour(raw);
    if (raw.get_depth(3) != -1) throw std::logic_error("tree modified");
    check(tour.get_edge(0), F(2));
    check(tour.prod_edge(1), compose(F(4), F(2)));
    tour.set_vertex(3, F(9));
    tour.set_vertex(1, F(2));
    tour.set_vertex(2, F(3));
    // 1 と 2 は LCA からどちらも軽辺側。頂点 3 はちょうど一度含める。
    check(tour.path_prod_vertex(1, 2), compose(compose(F(2), F(9)), F(3)));
    check(tour.path_prod_edge(1, 2), compose(compose(F(2), F(4)), F(7)));
    check(tour.path_prod_edge(5, 1), compose(compose(F(3), F(1)), compose(F(4), F(2))));
    check(tour.path_prod_edge(3, 3), identity());
    tour.add_edge(2, F(5));
    check(tour.path_prod_edge(2, 1), compose(compose(F(7), compose(F(4), F(5))), F(2)));

    // 重みから F を作れない場合、辺の初期値は全て単位元。
    Tree<Weight> t(3);
    t.add_edge(0, 1, Weight(3));
    t.add_edge(0, 2, Weight(7));
    Tour empty(t);
    check(empty.prod_edge(2), identity());
    empty.add_edge(0, F(1));
    check(empty.path_prod_edge(1, 2), F(1));
    empty.set_edge(1, F(4));
    check(empty.path_prod_edge(2, 1), compose(F(4), F(1)));
}

template <class Fn>
void invalid(Fn fn) {
    try {
        fn();
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::logic_error("expected invalid_argument");
}

void regression() {
    without_build();
    invalid([] { Tour t(Tree<>(0)); });
    invalid([] { Tour t(Tree<>(2)); });
    invalid([] { Tour t(Tree<>(1), {}); });
    invalid([] { Tour t(Tree<>(1), {identity()}, {identity()}); });
    invalid([] {
        Tree<> tree(3);
        tree.add_edge(0, 1);
        tree.add_edge(0, 1);
        Tour t(tree);
    });
    std::mt19937 rng(7641);
    auto pick = [&](int n) { return int(rng() % n); };
    for (int trial = 0; trial < 160; ++trial) {
        int n = 1 + trial / 4, shape = (n + trial) % 4;
        std::vector<int> id(n), parent(n, -1), edge(n, -1), order(n - 1);
        std::iota(id.begin(), id.end(), 0);
        std::shuffle(id.begin(), id.end(), rng);
        std::iota(order.begin(), order.end(), 1);
        std::shuffle(order.begin(), order.end(), rng);
        Tree<> tree(n, id[0]);
        std::vector<F> vertices(n, identity()), edges;
        for (int i : order) {
            int p = shape == 0 ? 0 : shape == 1 ? i - 1 : pick(i);
            int u = id[p], v = id[i], w = pick(61) - 30;
            parent[v] = u;
            edge[v] = int(edges.size());
            edges.emplace_back(w);
            if (trial % 4 < 2) tree.add_directed_edge(u, v, w);
            else tree.add_edge(v, u, w);
        }
        if (trial % 2) tree.build();
        Tour tour(tree);
        for (int i = 0; i + 1 < n; ++i) check(tour.get_edge(i), edges[i]);
        for (int step = 0; step < 200; ++step) {
            int u = pick(n), v = pick(n);
            F delta(pick(61) - 30);
            if (step % 2 || n == 1) {
                vertices[u] = compose(vertices[u], delta);
                tour.add_vertex(u, delta);
            } else {
                int i = pick(n - 1);
                edges[i] = delta;
                tour.set_edge(i, delta);
            }
            if (step % 7 == 0) u = id[0];
            if (step % 11 == 0) v = u;
            auto path = [&](int x) {
                std::vector<int> p;
                for (; x != -1; x = parent[x]) p.push_back(x);
                return p;
            };
            auto a = path(u), b = path(v);
            int lca = -1;
            while (!a.empty() && !b.empty() && a.back() == b.back()) {
                lca = a.back();
                a.pop_back();
                b.pop_back();
            }
            F down = vertices[lca], down_edge = identity();
            for (auto it = b.rbegin(); it != b.rend(); ++it) {
                down = compose(down, vertices[*it]);
                down_edge = compose(down_edge, edges[edge[*it]]);
            }
            check(tour.ancestor_prod_vertex(lca, v), down);
            check(tour.ancestor_prod_edge(lca, v), down_edge);
            if (step < 10) continue; // 逆順積の構築前にも更新する。
            F up = identity(), up_edge = identity();
            for (int x : a) {
                up = compose(up, vertices[x]);
                up_edge = compose(up_edge, edges[edge[x]]);
            }
            check(tour.path_prod_vertex(u, v), compose(up, down));
            check(tour.path_prod_edge(u, v), compose(up_edge, down_edge));
        }
    }
}

using LL = long long;
LL add(LL x, LL y) { return x + y; }
LL zero() { return 0; }
LL neg(LL x) { return -x; }
using Group = EulerTour_Group<LL, add, zero, neg>;
using Clock = std::chrono::steady_clock;

void bench(const std::string& shape, bool skew, int n, int q) {
    std::mt19937 rng(7641);
    Tree<> tree(n);
    std::vector<LL> values(n);
    for (int i = 1; i < n; ++i) {
        int p = int(rng() % i);
        if (shape == "star") p = 0;
        if (shape == "chain") p = i - 1;
        if (shape == "binary") p = (i - 1) / 2;
        tree.add_edge(p, i, 1 + rng() % 1000);
    }
    for (auto& x : values) x = rng() % 1000;
    std::vector<int> hot(64);
    for (int& x : hot) x = int(rng() % n);
    auto pick = [&]() { return skew ? hot[rng() % hot.size()] : int(rng() % n); };
    std::vector<std::pair<int, int>> queries(q);
    for (auto& p : queries) p = {pick(), pick()};
    std::uint64_t hash = 0;
    auto mix = [&](LL x) { hash = hash * 1000000007 + x; };
    auto a = Clock::now();
    Group tour(tree, values);
    auto b = Clock::now();
    tour.prepare_path_vertex();
    tour.prepare_path_edge();
    auto c = Clock::now();
    for (auto [u, v] : queries) tour.add_vertex(u, v);
    auto d = Clock::now();
    for (auto [u, v] : queries) mix(tour.path_prod_vertex(u, v));
    auto f = Clock::now();
    for (auto [u, v] : queries) mix(tour.path_prod_edge(u, v));
    auto g = Clock::now();
    for (auto [u, v] : queries) mix(tour.prod_edge(v));
    auto h = Clock::now();
    std::cout << shape << (skew ? " hot" : " uniform");
    for (auto dt : {b - a, c - b, d - c, f - d, g - f, h - g})
        std::cout << ' ' << std::chrono::duration<double, std::milli>(dt).count();
    std::cout << ' ' << hash << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) regression();
    else if ((argc == 2 || argc == 4) && std::string(argv[1]) == "--bench") {
        int n = argc == 4 ? std::stoi(argv[2]) : 100000;
        int q = argc == 4 ? std::stoi(argv[3]) : 200000;
        if (n < 1 || q < 1) return 1;
        std::cout << "tree access build_ms prepare_ms add_ms path_vertex_ms path_edge_ms root_edge_ms hash\n";
        for (auto shape : {"random", "binary", "star", "chain"})
            for (bool skew : {false, true}) bench(shape, skew, n, q);
    } else return 1;
}
