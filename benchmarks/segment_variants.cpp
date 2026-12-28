// g++ -std=c++17 -I"$ACL_INCLUDE_DIR" -O3 -DNDEBUG benchmarks/segment_variants.cpp -o bench
// ./bench [N=200000] [Q=200000] [repeats=3]
// 初回を除いた中央値。構築・破棄も含めたミリ秒。乱数生成は計測対象外。
#include "../DataStructure/DynamicSegtree.hpp"
#include "../DataStructure/LazySegtree.hpp"
#include "../DataStructure/PersistentSegtree.hpp"
#include "../DataStructure/SegmentTreeBeats.hpp"
#include <atcoder/lazysegtree>
#include <atcoder/modint>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

namespace {
using I = long long;
using Mint = atcoder::modint998244353;
struct Query { int l, r, pos, type, a, b; };
struct Aggregate { Mint sum; int len; };
struct Tag { Mint a, b; };
Aggregate combine(Aggregate a, Aggregate b) { return {a.sum + b.sum, a.len + b.len}; }
Aggregate empty_sum() { return {0, 0}; }
Aggregate apply(Tag f, Aggregate x) { return {x.sum * f.a + x.len * f.b, x.len}; }
Tag compose(Tag f, Tag g) { return {f.a * g.a, f.a * g.b + f.b}; }
Tag id() { return {1, 0}; }
using ACL = atcoder::lazy_segtree<Aggregate, combine, empty_sum, Tag, apply, compose, id>;
I plus_value(I a, I b) { return a + b; }
I zero() { return 0; }

template <class F>
I run(const char* name, int repeats, F work) {
    I reference = work();
    std::vector<double> times;
    for (int rep = 0; rep < repeats; ++rep) {
        auto start = std::chrono::steady_clock::now();
        I value = work();
        auto elapsed = std::chrono::steady_clock::now() - start;
        if (value != reference) std::abort();
        times.push_back(std::chrono::duration<double, std::milli>(elapsed).count());
    }
    std::sort(times.begin(), times.end());
    std::cout << name << " " << std::fixed << std::setprecision(2) << times[repeats / 2]
              << " ms  checksum=" << reference << '\n';
    return reference;
}
} // namespace

int main(int argc, char** argv) {
    int n = argc > 1 ? std::atoi(argv[1]) : 200000;
    int q = argc > 2 ? std::atoi(argv[2]) : 200000;
    int repeats = argc > 3 ? std::atoi(argv[3]) : 3;
    if (n <= 0 || q <= 0 || repeats <= 0) return 1;
    std::mt19937 rng(756413);
    std::vector<Query> queries(q);
    for (auto& x : queries) {
        int a = rng() % n, b = rng() % n;
        x = {std::min(a,b), std::max(a,b) + 1, int(rng() % n), int(rng() % 4),
             int(rng() % 2001) - 1000, int(rng() % 2001) - 1000};
    }
    const std::vector<Mint> init(n, 1);
    const std::vector<Aggregate> init_acl(n, {1, 1});
    I acl = run("ACL affine", repeats, [&] {
        ACL seg(init_acl);
        I out = 0;
        for (auto x : queries) {
            if (x.type < 2) seg.apply(x.l, x.r, {x.a, x.b});
            else out += seg.prod(x.l, x.r).sum.val();
        }
        return out;
    });
    I affine = run("RangeAffineSum", repeats, [&] {
        RangeAffineSum<Mint> seg(init);
        I out = 0;
        for (auto x : queries) {
            if (x.type < 2) seg.apply(x.l, x.r, x.a, x.b);
            else out += seg.sum(x.l, x.r).val();
        }
        return out;
    });
    if (affine != acl) return 2;
    run("RangeAddSetSum", repeats, [&] {
        RangeAddSetSum<I> seg(n);
        I out = 0;
        for (auto x : queries) {
            if (!x.type) seg.add(x.l, x.r, x.a);
            else if (x.type == 1) seg.assign(x.l, x.r, x.a);
            else out += seg.sum(x.l, x.r);
        }
        return out;
    });
    run("RangeFlip", repeats, [&] {
        RangeFlip seg(n);
        I out = 0;
        for (auto x : queries) {
            if (x.type < 2) seg.flip(x.l, x.r);
            else out += seg.inversions(x.l, x.r);
        }
        return out;
    });
    run("SegmentTreeBeats", repeats, [&] {
        SegmentTreeBeats<I> seg(n);
        I out = 0;
        for (auto x : queries) {
            if (!x.type) seg.add(x.l, x.r, x.a);
            else if (x.type == 1) seg.chmin(x.l, x.r, x.a);
            else if (x.type == 2) seg.chmax(x.l, x.r, x.a);
            else out += seg.sum(x.l, x.r);
        }
        return out;
    });
    I dynamic = run("DynamicSegtree (sparse)", repeats, [&] {
        constexpr I scale = 1000000007;
        DynamicSegtree<I, plus_value, zero> seg(n * scale);
        seg.reserve(std::min(n, q / 2 + 1));
        I out = 0;
        for (auto x : queries) {
            if (x.type < 2) seg.add(x.pos * scale, x.a);
            else out += seg.prod(x.l * scale, x.r * scale);
        }
        return out;
    });
    I persistent = run("PersistentSegtree", repeats, [&] {
        PersistentSegtree<I, plus_value, zero> seg(n);
        I out = 0;
        for (auto x : queries) {
            if (x.type < 2) seg.add(x.pos, x.a);
            else out += seg.prod(x.l, x.r);
        }
        return out;
    });
    if (dynamic != persistent) return 3;
}
