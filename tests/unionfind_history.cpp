#include "../DataStructure/RollbackUnionFind.hpp"
#include "../DataStructure/PartiallyPersistentUnionFind.hpp"
#include "../DataStructure/PersistentUnionFind.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
void check_at(int line, bool ok) {
    if (!ok) {
        std::cerr << "UnionFind history regression failed at line " << line << '\n';
        std::abort();
    }
}
#define check(...) check_at(__LINE__, (__VA_ARGS__))

// 各時点の全頂点の代表元を保存する。併合は該当する頂点を列挙して書き換える。
struct State {
    std::vector<int> id;
    int count;
    explicit State(int n) : id(n), count(n) { std::iota(id.begin(), id.end(), 0); }
    int size(int u) const { return int(std::count(id.begin(), id.end(), id[u])); }
    std::pair<int, int> join(int u, int v) {
        int a = id[u], b = id[v];
        if (a == b) return {a, -1};
        if (size(a) < size(b)) std::swap(a, b);
        std::replace(id.begin(), id.end(), b, a);
        --count;
        return {a, b};
    }
};

template <class UF, class... Time>
void compare(const UF& uf, const State& state, Time... t) {
    int n = int(state.id.size());
    check(uf.vertex_count() == n && uf.component_count(t...) == state.count);
    check(uf.connected(t...) == (state.count <= 1));
    for (int u = 0; u < n; ++u) {
        check(uf.root(u, t...) == state.id[u] && uf.leader(u, t...) == state.id[u]);
        check(uf.size(u, t...) == state.size(u));
        int v = (u + 1) % n;
        check(uf.same(u, v, t...) == (state.id[u] == state.id[v]));
    }
}

template <class UF>
void update(UF& uf, State& state, int u, int v, int kind) {
    auto result = state.join(u, v);
    if (kind == 0) check(uf.merge(u, v) == result.first);
    else if (kind == 1) check(uf.unite(u, v) == (result.second != -1));
    else check(uf.merge_info(u, v) == result);
}

void random_history(int n, std::mt19937& rng) {
    RollbackUnionFind rb(n);
    PartiallyPersistentUnionFind pp(n);
    PersistentUnionFind full(n);
    std::vector<State> stack{State(n)}, timeline{State(n)}, versions{State(n)};
    for (int step = 1; step <= 160; ++step) {
        int u = rng() % n, v = rng() % n;
        int action = rng() % 8;
        if (action == 0) {
            check(rb.undo() == (stack.size() > 1));
            if (stack.size() > 1) stack.pop_back();
        } else if (action == 1) {
            std::size_t t = rng() % stack.size();
            rb.rollback(t);
            while (stack.size() > t + 1) stack.pop_back();
        } else {
            stack.push_back(stack.back());
            update(rb, stack.back(), u, v, step % 3);
        }
        check(rb.snapshot() == stack.size() - 1);
        compare(rb, stack.back());

        timeline.push_back(timeline.back());
        update(pp, timeline.back(), u, v, step % 3);
        check(pp.time() == timeline.size() - 1);
        std::size_t t = rng() % timeline.size();
        compare(pp, timeline[t], t);
        compare(pp, timeline.back());
        int x = rng() % n, y = rng() % n;
        std::optional<std::size_t> first;
        for (std::size_t i = 0; i < timeline.size(); ++i) {
            if (timeline[i].id[x] == timeline[i].id[y]) {
                first = i;
                break;
            }
        }
        check(pp.first_connected(x, y) == first && pp.first_connected(y, x) == first);

        int base = step % 3 == 0 ? step - 1 : int(rng() % step);
        versions.push_back(versions[base]);
        if (step % 7 == 0) {
            check(full.fork(base) == step);
        } else {
            versions.back().join(u, v);
            check((step % 3 == 0 ? full.merge(u, v) : full.merge(u, v, base)) == step);
        }
        check(full.version() == step && std::size_t(full.version_count()) == versions.size());
        compare(full, versions.back());
        compare(full, versions[base], base);
    }
    for (int i = 0; i <= 160; ++i) {
        compare(pp, timeline[i], i);
        compare(full, versions[i], i);
    }
    while (rb.undo()) {
        check(stack.size() > 1);
        stack.pop_back();
        compare(rb, stack.back());
    }
    check(stack.size() == 1 && rb.snapshot() == 0);
}

template <class UF>
void resets() {
    UF uf;
    compare(uf, State(0));
    uf.reset(3);
    uf.merge(2, 0);
    uf.reset();
    compare(uf, State(3));
    uf.reset(0);
    compare(uf, State(0));
    try {
        uf.reset(-1);
        check(false);
    } catch (const std::length_error&) {}
}

void deep_history() {
    constexpr int n = 4096;
    RollbackUnionFind rb(n);
    PartiallyPersistentUnionFind pp(n);
    PersistentUnionFind full(n);
    for (int w = 1; w < n; w *= 2) {
        for (int u = 0; u < n; u += 2 * w) {
            rb.merge(u, u + w);
            pp.merge(u, u + w);
            full.merge(u, u + w);
        }
        int t = n - n / (2 * w);
        check(rb.root(n - 1) == n - 2 * w && pp.size(n - 1, t) == 2 * w);
        check(full.root(n - 1, t) == n - 2 * w && full.size(n - 1, t - 1) == w);
    }
    for (int w = n; w >= 2; w /= 2) {
        int t = n - n / w;
        rb.rollback(t - 1);
        check(rb.size(n - 1) == w / 2 && full.size(n - 1, t) == w);
        check(pp.first_connected(n - w, n - 1) == std::size_t(t));
    }
    pp.reset();
    for (int i = 1; i < n; ++i) pp.merge(0, i);
    for (int t = 0; t < n; ++t) check(pp.size(0, t) == t + 1);
}

void boundaries() {
    resets<RollbackUnionFind>();
    resets<PartiallyPersistentUnionFind>();
    resets<PersistentUnionFind>();
    RollbackUnionFind rb(2);
    PartiallyPersistentUnionFind pp(2);
    for (int i = 0; i < 100000; ++i) {
        check(!rb.unite(1, 1) && !pp.unite(0, 0));
    }
    check(rb.unite(1, 0) && !rb.unite(0, 1));
    check(rb.undo() && rb.same(0, 1));
    check(rb.undo() && !rb.same(0, 1));
    rb.rollback(0);
    check(!rb.undo());
    check(pp.unite(0, 1) && pp.first_connected(0, 1) == 100001u);
    check(pp.size(1, 100000) == 1 && pp.size(1, 100001) == 2);
    rb.reset();
    pp.reset();
    check(rb.snapshot() == 0 && pp.time() == 0 && !pp.first_connected(0, 1));

    // 全頂点分を確保せず、int の最上位の桁まで区別する。
    const int limit = std::numeric_limits<int>::max();
    PersistentUnionFind sparse(limit);
    int high = sparse.merge(limit - 1, 0);
    int low = sparse.merge(0, 1, 0);
    check(sparse.size(0, high) == 2 && sparse.root(0, high) == limit - 1);
    check(sparse.component_count(low) == limit - 1 && !sparse.same(0, limit - 1, low));

    // 同じ葉の近傍と遠く離れた頂点を更新し、親版と兄弟版が独立か調べる。
    for (int k : {8, 64, 512, 4096, 32768}) {
        for (int n : {k - 1, k, k + 1}) {
            PersistentUnionFind uf(n);
            int a = uf.merge(n - 1, n - 2, 0);
            int b = uf.merge(0, n - 1, 0);
            int c = uf.merge(0, n - 2, a);
            check(uf.root(0, c) == n - 1 && uf.size(0, c) == 3);
            check(uf.size(n - 1, a) == 2 && uf.size(0, a) == 1);
            check(uf.root(n - 1, b) == 0 && !uf.same(0, n - 2, b));
            check(uf.component_count(0) == n && uf.size(n - 2, 0) == 1);
            uf.reset();
            check(uf.version() == 0 && uf.version_count() == 1 && uf.component_count() == n);
        }
    }
}
} // namespace

int main() {
    boundaries();
    deep_history();
    std::mt19937 rng(1234567);
    for (int i = 0; i < 100; ++i) random_history(1 + i % 24, rng);
    std::cout << "UnionFind history tests passed\n";
}
