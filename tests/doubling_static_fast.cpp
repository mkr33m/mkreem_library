#include "../Algorithm/BidirectionalDoubling.hpp"
#include "../Algorithm/LazyDoubling.hpp"
#include "../Graph/TreeDoubling.hpp"
#include <cassert>
#include <numeric>
#include <random>
#include <string>

namespace {
using K = std::uint64_t;
constexpr K all = UINT64_MAX;

// Composition in visit order; no default constructor, no commutativity.
struct Affine {
    K a, b;
    Affine(K a, K b) : a(a), b(b) {}
    bool operator==(const Affine& y) const { return a == y.a && b == y.b; }
};
Affine op(Affine x, Affine y) { return {x.a * y.a, x.b * y.a + y.b}; }
Affine e() { return {1, 0}; }
using Dense = Doubling<Affine, op, e>;
using Both = BidirectionalDoubling<Affine, op, e>;

template<class Error, class F>
void rejects(F f) {
    try { f(); } catch (const Error&) { return; }
    assert(false);
}

void permutations() {
    std::mt19937_64 random(8181);
    for (int n : {0, 1, 2, 3, 7, 16, 33, 64, 127}) {
        std::vector<int> p(n), q(n);
        std::iota(p.begin(), p.end(), 0);
        std::shuffle(p.begin(), p.end(), random);
        std::vector<Affine> a, b;
        for (int i = 0; i < n; ++i) {
            q[p[i]] = i;
            a.emplace_back(random() | 1, random());
            b.emplace_back(random() | 1, random());
        }
        Both db(p, a, b, 0);
        BidirectionalDoubling<> plain(p, 0);
        for (int i = 0; i < n; ++i) {
            assert(db.next_vertex(i) == p[i] && db.prev_vertex(i) == q[i]);
            assert(plain.next_vertex(i) == p[i] && plain.prev_vertex(i) == q[i]);
        }
        rejects<std::out_of_range>([&] { db.to_forward(-1, 1); });
        rejects<std::out_of_range>([&] { plain.to_backward(n, 0); });
        rejects<std::invalid_argument>([&] { db.prod_backward(-1, 1, 0); });
        for (K k : {K(1), K(2), K(9), K(4), K(1) << 63, all}) {
            db.reserve(k);
            plain.reserve(k);
            assert(db.max_k() >= k && db.max_k() == plain.max_k());
        }
        const Dense f(p, a, all), g(q, b, all);
        for (K k : {K(0), K(1), K(128), K(random()), K(1) << 63, all}) {
            K l = k >> 1;
            auto batch = f.jump_all(k);
            auto prod = f.prod_all(k);
            auto to = f.to_all(k);
            for (int v = -1; v < n; ++v) {
                assert(db.jump_forward(v, k) == f.jump(v, k));
                assert(db.jump_backward(v, k) == g.jump(v, k));
                assert(db.prod_forward(v, l, k) == f.prod(v, l, k));
                assert(db.prod_backward(v, l, k) == g.prod(v, l, k));
                assert(plain.jump_forward(v, k) == f.to(v, k));
                assert(plain.jump_backward(v, k) == g.to(v, k));
                assert(db.jump(v, INT64_MIN) == g.jump(v, K(1) << 63));
                if (v != -1) {
                    assert(batch[v] == f.jump(v, k));
                    assert(prod[v] == batch[v].second && to[v] == batch[v].first);
                }
            }
        }
    }
    rejects<std::invalid_argument>([] { BidirectionalDoubling<> bad({1, 1, 0}); });
    rejects<std::invalid_argument>([] { BidirectionalDoubling<> bad({0, -1}); });
    rejects<std::invalid_argument>([] { Both bad({0, 1}, {e()}, 0); });
}

struct Key {
    int i;
    explicit Key(int i) : i(i) {}
    bool operator==(const Key& x) const { return i == x.i; }
};
struct Hash { std::size_t operator()(const Key& x) const { return x.i % 17; } };

void memoization() {
    constexpr int n = 513;
    int calls = 0;
    auto next = [&](const Key& v) { ++calls; return Key((v.i + 1) % n); };
    auto value = [](const Key& v) { return Affine{K(v.i * 2 + 1), K(v.i)}; };
    SparseDoubling<Key, Affine, op, e, Hash> sparse(next, value);
    assert(sparse.jump(Key(0), 0) == std::make_pair(Key(0), e()));
    assert(sparse.cached_entries() == 0 && calls == 0);
    std::vector<int> p(n);
    std::vector<Affine> a;
    for (int i = 0; i < n; ++i) {
        p[i] = (i + 1) % n;
        a.push_back(value(Key(i)));
    }
    const Dense dense(p, a, all);
    LazyDoubling<Affine, op, e> lazy(p, a);
    for (int i = 0; i < n; ++i) {
        auto [v, x] = dense.jump(i, all);
        assert(sparse.jump(Key(i), all) == std::make_pair(Key(v), x));
        assert(lazy.jump(i, all) == std::make_pair(v, x));
    }
    assert(calls == n && sparse.cached_entries() == n * 64);
    for (int b = 0; b < 64; ++b) assert(sparse.cached_states(b) == n);
    auto saved = sparse;
    sparse.clear_cache();
    assert(sparse.cached_entries() == 0 && saved.cached_entries() == n * 64);
    assert(saved.to(Key(6), 123) == Key(129) && calls == n);
    assert(sparse.to(Key(6), 123) == Key(129) && calls == n + 123);
    LazyDoubling<> stop(1, [](int v) { assert(v == 0); return -1; });
    assert(stop.to(0, all) == -1);
    assert(stop.cached_states(0) == 2 && stop.cached_states(63) == 1);
    rejects<std::out_of_range>([&] { stop.cached_states(64); });
}

int plus(int a, int b) { return a + b; }
int zero() { return 0; }
void tree_heights() {
    using T = TreeDoubling<int, plus, zero>;
    for (int h : {0, 1, 2, 3, 4, 7, 8, 63, 64, 65}) {
        // Two arms of equal depth, root with the largest vertex number.
        int n = 2 * h + 1, root = n - 1;
        Tree<> tree(n, root);
        for (int i = 0; i < root; ++i) tree.add_edge(i, std::min(i + 2, root), 0);
        tree.build();
        std::vector<int> a(n, 1);
        const T vertices(tree, a);
        const auto edges = T::from_edges(tree, a);
        assert(vertices.ancestor_prod(0, h + 1) == h + 1);
        assert(edges.ancestor_prod(0, h) == h);
        assert(vertices.weighted_ancestor(0, 0) == root);
        assert(vertices.max_right_ancestor(0, [](int) { return true; }) == root);
        if (!h) continue;
        assert(vertices.lca(0, 1) == root);
        assert(!vertices.is_ancestor(1, 0) && vertices.is_ancestor(root, 0));
        assert(vertices.path_prod(0, 1) == n && edges.path_prod(0, 1) == n - 1);
    }
}
} // namespace

int main() {
    permutations();
    memoization();
    tree_heights();
}
