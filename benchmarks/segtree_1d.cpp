// g++ -std=c++17 -I"$ACL_INCLUDE_DIR" -O3 -DNDEBUG benchmarks/segtree_1d.cpp -o bench
// ./bench [N=200000] [Q=300000] [repeats=5] [max_width=0] [distribution=0] [update_pct=50]
// 幅 0 は制限なし。座標分布は 0 が通常、1 が外れ値 1 個、2 が離れた 2 群。
// 初回を捨てて中央値を出す。混合操作には構築・乱数生成・ID の前計算を含めない。
#include "../DataStructure/CompressedSegtree.hpp"
#include "../DataStructure/DualSegtree.hpp"
#include "../DataStructure/Segtree.hpp"
#include <atcoder/lazysegtree>
#include <atcoder/modint>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

namespace {
using I = long long;
using Hash = std::uint64_t;
using Mint = atcoder::modint998244353;
I add(I x, I y) { return x + y; }
I zero() { return 0; }
struct Tag { Mint a, b; };
Mint mapping(Tag f, Mint x) { return f.a * x + f.b; }
Tag compose(Tag f, Tag g) { return {f.a * g.a, mapping(f, g.b)}; }
Tag id() { return {1, 0}; }

// 区間加算の比較用。可換なので伝播は不要。
struct IterativeAdd {
    int n;
    std::vector<I> tags;
    explicit IterativeAdd(int n) : n(n), tags(2 * n) {}
    void apply(int l, int r, I x) {
        for (l += n, r += n; l < r; l >>= 1, r >>= 1) {
            if (l & 1) tags[l++] += x;
            if (r & 1) tags[--r] += x;
        }
    }
    I get(int i) const {
        I x = 0;
        for (i += n; i; i >>= 1) x += tags[i];
        return x;
    }
};

// 非可換作用の比較用。更新前に境界だけを降ろし、取得時は葉から順に適用。
struct IterativeAffine {
    int base = 1, height = 0;
    std::vector<Tag> lazy;
    std::vector<Mint> data;
    explicit IterativeAffine(int n) : data(n, 1) {
        while (base < n) { base <<= 1; ++height; }
        lazy.assign(base, id());
    }
    void mark(int k, Tag f) {
        if (k < base) lazy[k] = compose(f, lazy[k]);
        else data[k - base] = mapping(f, data[k - base]);
    }
    void push(int k) {
        if (lazy[k].a == 1 && lazy[k].b == 0) return;
        mark(2 * k, lazy[k]);
        mark(2 * k + 1, lazy[k]);
        lazy[k] = id();
    }
    void apply(int l, int r, Tag f) {
        l += base;
        r += base;
        for (int h = height; h; --h) {
            if (l >> h << h != l) push(l >> h);
            if (r >> h << h != r) push((r - 1) >> h);
        }
        while (l < r) {
            if (l & 1) mark(l++, f);
            if (r & 1) mark(--r, f);
            l >>= 1;
            r >>= 1;
        }
    }
    Mint get(int i) const {
        Mint x = data[i];
        for (int k = (i + base) / 2; k; k >>= 1) x = mapping(lazy[k], x);
        return x;
    }
};

struct Aggregate { Mint sum; int len; };
Aggregate merge(Aggregate x, Aggregate y) { return {x.sum + y.sum, x.len + y.len}; }
Aggregate empty_sum() { return {0, 0}; }
Aggregate map_sum(Tag f, Aggregate x) { return {f.a * x.sum + f.b * x.len, x.len}; }
using ACL = atcoder::lazy_segtree<Aggregate, merge, empty_sum, Tag, map_sum, compose, id>;
Mint value(Aggregate x) { return x.sum; }
Mint value(Mint x) { return x; }

template <class Init, class Run, class Check = Hash (*)(Hash)>
Hash measure(const char* name, int q, int repeats, Init init, Run run,
             Check check = [](Hash h) { return h; }, const char* unit = "ns/op") {
    std::vector<double> times;
    Hash expected = 0;
    for (int t = 0; t <= repeats; ++t) {
        auto tree = init();
        auto start = std::chrono::steady_clock::now();
        auto result = run(tree);
        auto elapsed = std::chrono::steady_clock::now() - start;
        Hash hash = check(result);
        if (!t) expected = hash;
        else {
            if (hash != expected) std::abort();
            times.push_back(std::chrono::duration<double, std::nano>(elapsed).count() / q);
        }
    }
    std::sort(times.begin(), times.end());
    std::cout << name << "  " << std::fixed << std::setprecision(2)
              << (times[(repeats - 1) / 2] + times[repeats / 2]) / 2
              << ' ' << unit << "  checksum=" << expected << '\n';
    return expected;
}
} // namespace

int main(int argc, char** argv) {
    int n = argc > 1 ? std::atoi(argv[1]) : 200000;
    int q = argc > 2 ? std::atoi(argv[2]) : 300000;
    int repeats = argc > 3 ? std::atoi(argv[3]) : 5;
    int width = argc > 4 ? std::atoi(argv[4]) : 0;
    if (n <= 0 || n > (1 << 29) || q <= 0 || repeats <= 0 || width < 0) return 1;
    int distribution = argc > 5 ? std::atoi(argv[5]) : 0;
    int update_pct = argc > 6 ? std::atoi(argv[6]) : 50;
    if (distribution < 0 || distribution > 2 || update_pct < 0 || update_pct > 100) return 1;
    std::cout << "N=" << n << " Q=" << q << " repeats=" << repeats << " max_width=" << width
              << " distribution=" << distribution << " update_pct=" << update_pct << '\n';
    std::mt19937 rng(1234567);
    std::vector<I> coords(n);
    I cur = -500000LL * n;
    for (I& coord : coords) {
        cur += 2 + rng() % 2000000;
        coord = cur;
    }
    if (distribution == 1) coords.back() = 1LL << 62;
    if (distribution == 2) {
        for (int i = n / 2; i < n; ++i) coords[i] += 1LL << 62;
    }
    struct Query { int l, r, pos, delta; Tag f; bool update; };
    struct SparseQuery { I l, r; int delta; bool update; };
    std::vector<Query> queries(q);
    std::vector<SparseQuery> sparse(q);
    for (int i = 0; i < q; ++i) {
        int l = rng() % n, r = rng() % n;
        if (width) r = l + rng() % std::min(width, n - l);
        else if (l > r) std::swap(l, r);
        int pos = rng() % n, delta = int(rng() % 2001) - 1000;
        bool update = int(rng() % 100) < update_pct;
        queries[i] = {l, r + 1, pos, delta, {rng(), rng()}, update};
        sparse[i] = {update ? coords[pos] : coords[l] - 1, coords[r] + 1, delta, update};
    }

    auto plain = [&] { return Segtree<I, add, zero>(n); };
    auto compressed = [&] { return CompressedSegtree<I, add, zero>(coords); };
    auto rank = [&](I x) {
        return int(std::lower_bound(coords.begin(), coords.end(), x) - coords.begin());
    };
    Hash ref = measure("lower_bound + Segtree", q, repeats, plain, [&](auto& t) {
        Hash h = 0;
        for (auto x : sparse) {
            if (x.update) t.add(rank(x.l), x.delta);
            else h = h * 1000003 + t.prod(rank(x.l), rank(x.r));
        }
        return h * 1000003 + t.all_prod();
    });
    if (ref != measure("CompressedSegtree", q, repeats, compressed, [&](auto& t) {
        Hash h = 0;
        for (auto x : sparse) {
            if (x.update) t.add(x.l, x.delta);
            else h = h * 1000003 + t.prod(x.l, x.r);
        }
        return h * 1000003 + t.all_prod();
    })) return 2;
    if (ref != measure("Segtree (IDs)", q, repeats, plain, [&](auto& t) {
        Hash h = 0;
        for (auto x : queries) {
            if (x.update) t.add(x.pos, x.delta);
            else h = h * 1000003 + t.prod(x.l, x.r);
        }
        return h * 1000003 + t.all_prod();
    })) return 2;
    if (ref != measure("CompressedSegtree (IDs)", q, repeats, compressed, [&](auto& t) {
        Hash h = 0;
        for (auto x : queries) {
            if (x.update) t.add_by_id(x.pos, x.delta);
            else h = h * 1000003 + t.prod_by_id(x.l, x.r);
        }
        return h * 1000003 + t.all_prod();
    })) return 2;

    auto run_add = [&](auto& t) {
        Hash h = 0;
        for (auto x : queries) {
            if (x.update) t.apply(x.l, x.r, x.delta);
            else h = h * 1000003 + t.get(x.pos);
        }
        return h * 1000003 + t.get(queries.back().l);
    };
    ref = measure("Iterative add", q, repeats, [&] { return IterativeAdd(n); }, run_add);
    if (ref != measure("DualSegtree (commutative)", q, repeats,
                       [&] { return DualSegtree<I, add, zero, true>(n); }, run_add)) return 3;

    auto run_affine = [&](auto& t) {
        Hash h = 0;
        for (auto x : queries) {
            if (x.update) t.apply(x.l, x.r, x.f);
            else h = h * 1000003 + value(t.get(x.pos)).val();
        }
        return h * 1000003 + value(t.get(queries.back().l)).val();
    };
    using Dual = DualSegtreeAction<Mint, Tag, mapping, compose, id>;
    ref = measure("Iterative affine", q, repeats, [&] { return IterativeAffine(n); }, run_affine);
    if (ref != measure("ACL lazy_segtree (affine + sum)", q, repeats,
                       [&] { return ACL(std::vector<Aggregate>(n, {1, 1})); }, run_affine)) return 4;
    if (ref != measure("DualSegtreeAction (affine)", q, repeats,
                       [&] { return Dual(n, 1); }, run_affine)) return 4;

    // 構築・全消去・全点取得は 1 要素あたり。結果の走査と破棄は計測の外。
    using Compressed = CompressedSegtree<I, add, zero>;
    std::vector<std::pair<I, I>> initial;
    initial.reserve(n);
    for (int i = 0; i < n; ++i) initial.emplace_back(coords[i], i + 1);
    measure("CompressedSegtree sorted build", n, repeats, [&] { return &initial; },
            [](auto v) { return Compressed(*v); }, [&](const Compressed& t) {
        Hash h = 0;
        if (t.size() != n || t.all_prod() != I(n) * (n + 1) / 2) std::abort();
        for (int i = 0; i < n; ++i) {
            if (t.point(i) != coords[i] || t.get_by_id(i) != i + 1) std::abort();
            h = h * 1000003 + t.get_by_id(i);
        }
        return h;
    }, "ns/element");
    Compressed reuse(initial);
    measure("CompressedSegtree clear", n, repeats, [&] {
        reuse.set_by_id(n / 2, 42);
        return &reuse;
    }, [](auto t) { t->clear(); return t; }, [&](const Compressed* t) {
        if (t->size() != n || t->all_prod() != 0) std::abort();
        for (int i = 0; i < n; ++i)
            if (t->point(i) != coords[i] || t->get_by_id(i) != 0) std::abort();
        return Hash(t->size());
    }, "ns/element");

    // 区間作用の残る木を用意し、差分配列で求めた全点と照合する。
    using Sum = DualSegtree<I, add, zero, true>;
    Sum prepared(n);
    std::vector<I> expected(n + 1);
    for (auto x : queries) {
        prepared.apply(x.l, x.r, x.delta);
        expected[x.l] += x.delta;
        expected[x.r] -= x.delta;
    }
    expected.resize(n);
    for (int i = 1; i < n; ++i) expected[i] += expected[i - 1];
    auto check = [&](const std::vector<I>& a) {
        if (a != expected) std::abort();
        Hash h = 0;
        for (I x : a) h = h * 1000003 + x;
        return h;
    };
    measure("DualSegtree materialize", n, repeats, [&] { return &prepared; },
            [](auto t) { return t->materialize(); }, check, "ns/element");
    for (auto x : queries) expected[x.pos] = x.delta;
    measure("DualSegtree set", q, repeats, [&] { return prepared; }, [&](Sum& t) {
        for (auto x : queries) t.set(x.pos, x.delta);
        return &t;
    }, [&](const Sum* t) { return check(t->materialize()); });
}
