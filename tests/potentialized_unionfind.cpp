#include "../DataStructure/Potentialized_UnionFind.hpp"
// -DNDEBUG でもライブラリの release 設定を保ったままテストの assert を実行する。
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <limits>
#include <optional>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

using Result = PotentialMergeResult;
using I64 = long long;

void boundaries() {
    WeightedUnionFind<I64> uf(0);
    assert(uf.component_count() == 0 && uf.groups().empty());
    assert(uf.roots().empty() && uf.potentials().empty());
    uf.reset(1);
    assert(uf.try_merge(0, 0, 0) == Result::already_satisfied);
    assert(uf.try_merge(0, 0, 1) == Result::contradiction);
    assert(!uf.merge(0, 0, -1) && uf.size(0) == 1);

    uf.reset(4);
    assert(!uf.try_diff(1, 0));
    assert(uf.merge(1, 0, 4) && uf.root(1) == 0);
    assert(uf.merge(2, 1, 3) && uf.weight(2, 0) == 7);
    assert(uf.diff(0, 2) == -7 && uf.weight(2) == 7);
    assert(uf.try_merge(2, 0, 7) == Result::already_satisfied);
    assert(!uf.add_constraint(2, 0, -7) && uf.diff(2, 0) == 7);
    assert(uf.component_count() == 2 && !uf.same(2, 3));
    // 同一成分なら delta + weight(2) を計算するとオーバーフローする入力も無視する。
    assert(!uf.merge(1, 2, std::numeric_limits<I64>::max()));
    assert(uf.diff(2, 1) == 3);
    uf.reset(2);
    constexpr auto big = std::numeric_limits<I64>::max();
    assert(uf.merge(1, 0, big));
    assert(uf.diff(0, 1) == -big && uf.consistent(1, 0, big));
    try {
        uf.reset(-1);
        assert(false);
    } catch (const std::length_error&) {}
    assert(uf.diff(1, 0) == big);

    // 同じ値を持つ 2 頂点の差は 0。符号反転だけなら表現できない最小値を含む。
    uf.reset(3);
    constexpr auto low = std::numeric_limits<I64>::min();
    assert(uf.merge(1, 0, low) && uf.merge(2, 0, low));
    assert(uf.diff(2, 1) == 0 && uf.diff(1, 0) == low);
    // 根同士の差は big + 1 - 1 で、中間和だけが上限を超える。
    uf.reset(5);
    assert(uf.merge(1, 0, 1) && uf.merge(4, 0, 0) && uf.merge(3, 2, big));
    assert(uf.merge(1, 3, 1) && uf.diff(0, 2) == big && uf.weight(3) == 0);

    XorUnionFind<std::uint64_t> bits(3);
    constexpr auto high = std::uint64_t(1) << 63;
    assert(bits.merge(1, 0, high) && bits.merge(1, 2, 13));
    assert(bits.diff(0, 2) == (high ^ 13));
    ParityUnionFind parity(3);
    assert(parity.add_constraint(1, 0, 1) && parity.add_constraint(2, 1, 1));
    assert(!parity.add_constraint(2, 0, 1) && parity.diff(2, 0) == 0);
    XorUnionFind<bool> flags(3);
    assert(flags.merge(1, 0, true) && flags.merge(2, 1, true));
    assert(flags.find(2).second == false && flags.diff(1, 2));
}

// 従来の merge と weight はデフォルト構築も等値比較も不要。
struct Counted {
    struct S {
        int value;
        explicit S(int x) : value(x) {}
    };
    static inline int calls = 0;
    static S e() { return S(0); }
    static S op(S x, S y) { ++calls; return S(x.value + y.value); }
    static S inv(S x) { ++calls; return S(-x.value); }
};

void compressed_paths() {
    Potentialized_UnionFind<Counted> uf(256);
    for (int len = 1; len < 256; len *= 2) {
        for (int v = 0; v < 256; v += 2 * len) {
            assert(uf.merge(v + len, v, Counted::S(len)));
        }
    }
    assert(uf.weight(255, 0).value == 255);
    Counted::calls = 0;
    assert(uf.root(255) == 0 && uf.weight(255).value == 255);
    assert(!uf.merge(255, 0, Counted::S(123)));
    assert(Counted::calls == 0);
}

struct Add {
    using S = I64;
    static S e() { return 0; }
    static S op(S x, S y) { return x + y; }
    static S inv(S x) { return -x; }
    static S sample(std::mt19937& rng) { return int(rng() % 201) - 100; }
};

struct Permutation {
    using S = std::array<int, 4>;
    static S e() { return {0, 1, 2, 3}; }
    static S op(S x, S y) {
        for (int& v : y) v = x[v];
        return y;
    }
    static S inv(S x) {
        S y;
        for (int i = 0; i < 4; ++i) y[x[i]] = i;
        return y;
    }
    static S sample(std::mt19937& rng) {
        S p = e();
        std::shuffle(p.begin(), p.end(), rng);
        return p;
    }
};

template<class G>
void compare_with_bfs(std::mt19937& rng) {
    using S = typename G::S;
    for (int trial = 0; trial < 150; ++trial) {
        int n = 1 + rng() % 24;
        Potentialized_UnionFind<G> uf(n);
        std::vector<std::vector<std::pair<int, S>>> graph(n);
        // 各辺 x -> y は p(y) = p(x) * d を表す。
        auto bfs = [&](int start) {
            std::vector<std::optional<S>> dist(n);
            dist[start] = G::e();
            std::vector<int> queue{start};
            for (int i = 0; i < int(queue.size()); ++i) {
                int x = queue[i];
                for (const auto& [y, d] : graph[x]) {
                    if (dist[y]) continue;
                    dist[y] = G::op(*dist[x], d);
                    queue.push_back(y);
                }
            }
            return dist;
        };

        int components = n;
        for (int step = 0; step < 4 * n; ++step) {
            int u = rng() % n, v = rng() % n;
            auto old = bfs(v)[u];
            S d = old && rng() % 2 ? *old : G::sample(rng);
            bool ok = !old || *old == d;
            assert(uf.consistent(u, v, d) == ok);
            switch (rng() % 3) {
                case 0: assert(uf.merge(u, v, d) == !old); break;
                case 1: assert(uf.add_constraint(u, v, d) == ok); break;
                default:
                    assert(uf.try_merge(u, v, d) == (!old ? Result::merged :
                           ok ? Result::already_satisfied : Result::contradiction));
            }
            if (!old) {
                graph[v].emplace_back(u, d);
                graph[u].emplace_back(v, G::inv(d));
                --components;
            }
            assert(uf.component_count() == components);
            assert(uf.try_diff(u, v) == bfs(v)[u]);
            if (step != n / 2 && step != 4 * n - 1) continue;

            auto pots = uf.potentials();
            assert(int(pots.size()) == n);
            std::vector<int> roots;
            std::vector<std::vector<int>> groups;
            for (int x = 0; x < n; ++x) {
                auto dist = bfs(x);
                auto [r, w] = uf.find(x);
                assert(uf.leader(x) == r && uf.root(x) == r && uf.root(r) == r);
                assert(dist[r] && G::inv(*dist[r]) == w);
                assert(w == uf.potential(x) && w == uf.weight(x) && w == pots[x]);
                std::vector<int> members;
                for (int y = 0; y < n; ++y) {
                    assert(uf.same(y, x) == bool(dist[y]));
                    assert(uf.try_diff(y, x) == dist[y]);
                    if (dist[y]) {
                        members.push_back(y);
                        assert(uf.diff(y, x) == *dist[y] && uf.weight(y, x) == *dist[y]);
                    }
                }
                assert(uf.size(x) == int(members.size()));
                if (r == x) {
                    roots.push_back(r);
                    groups.push_back(members);
                }
            }
            assert(uf.roots() == roots && uf.groups() == groups);
        }
    }
}

int main() {
    boundaries();
    compressed_paths();
    std::mt19937 rng(0xC001D00D);
    compare_with_bfs<Add>(rng);
    compare_with_bfs<Permutation>(rng);
}
