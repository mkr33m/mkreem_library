// g++ -std=c++20 -O2 -DNDEBUG tests/bench/segtree.cpp -o /tmp/segtree-bench
// 旧版と比較するときは -DSEGTREE_HEADER='"/path/to/old/Segtree.hpp"' を追加。
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>
#ifndef SEGTREE_HEADER
#define SEGTREE_HEADER "../../DataStructure/Segtree.hpp"
#endif
#include SEGTREE_HEADER

using ll = long long;
ll sum(ll a, ll b) { return a + b; }
ll maximum(ll a, ll b) { return std::max(a, b); }
ll zero() { return 0; }
struct Affine { unsigned a, b; };
constexpr unsigned mod = 998244353;
Affine compose(Affine x, Affine y) {
    return {unsigned(std::uint64_t(x.a) * y.a % mod),
            unsigned((std::uint64_t(x.b) * y.a + y.b) % mod)};
}
Affine identity() { return {1, 0}; }
ll digest(Affine x) { return x.a + ll(x.b); }

// クエリ生成・更新前の初期化を計測に含めない。全試行の結果を照合する。
void noop() {}
template <class F, class Reset = decltype(&noop)>
void measure(const char* name, F f, Reset reset = noop) {
    constexpr int repeat = 5;
    double times[repeat];
    ll checksum = 0;
    for (int i = 0; i < repeat; ++i) {
        reset();
        auto start = std::chrono::steady_clock::now();
        ll value = f();
        auto end = std::chrono::steady_clock::now();
        if (i && checksum != value) std::abort();
        checksum = value;
        times[i] = std::chrono::duration<double, std::milli>(end - start).count();
    }
    std::sort(times, times + repeat);
    std::printf("%-18s %9.2f ms %lld\n", name, times[repeat / 2], checksum);
}

int main() {
    constexpr int n = 200000, q = 1000000;
    std::mt19937 rng(123);
    std::vector<ll> a(n);
    std::vector<Affine> b(n);
    for (int i = 0; i < n; ++i) {
        a[i] = rng() % 1000;
        b[i] = {unsigned(rng() % mod), unsigned(rng() % mod)};
    }
    struct Query { int l, r; ll limit; };
    std::vector<Query> qs(q);
    for (auto& x : qs) {
        x.l = rng() % n;
        x.r = rng() % (n + 1);
        x.limit = rng() % (n * 500);
        if (x.l > x.r) std::swap(x.l, x.r);
    }
    using Sum = Segtree<ll, sum, zero>;
    using Max = Segtree<ll, maximum, zero>;
    using Composite = Segtree<Affine, compose, identity>;
    measure("build sum x100", [&] {
        ll ans = 0;
        for (int i = 0; i < 100; ++i) ans += Sum(a).all_prod();
        return ans;
    });
    measure("build affine x100", [&] {
        ll ans = 0;
        for (int i = 0; i < 100; ++i) ans += digest(Composite(b).all_prod());
        return ans;
    });

    Sum s(a);
    Composite t(b);
    auto reset_sum = [&] { s = Sum(a); };
    auto query = [&](const char* name, auto f) {
        measure(name, [&] {
            ll ans = 0;
            for (auto x : qs) ans += f(x);
            return ans;
        });
    };
    query("prod sum", [&](Query x) { return s.prod(x.l, x.r); });
    query("prod affine", [&](Query x) { return digest(t.prod(x.l, x.r)); });
    query("prod short", [&](Query x) { return s.prod(x.l, std::min(n, x.l + 1 + x.r % 32)); });
    query("prod prefix", [&](Query x) { return s.prod(0, x.r); });
    query("prod suffix", [&](Query x) { return s.prod(x.l, n); });
    query("max_right", [&](Query x) { return s.max_right(x.l, [&](ll y) { return y <= x.limit; }); });
    query("min_left", [&](Query x) { return s.min_left(x.r, [&](ll y) { return y <= x.limit; }); });
    query("max_right short", [&](Query x) { return s.max_right(x.l, [&](ll y) { return y <= x.limit % 20000; }); });
    query("min_left short", [&](Query x) { return s.min_left(x.r, [&](ll y) { return y <= x.limit % 20000; }); });
    query("max_right from 0", [&](Query x) { return s.max_right(0, [&](ll y) { return y <= x.limit; }); });
    query("min_left from n", [&](Query x) { return s.min_left(n, [&](ll y) { return y <= x.limit; }); });
    measure("set+all_prod", [&] {
        ll ans = 0;
        for (auto x : qs) {
            s.set(x.l, x.r);
            ans += s.all_prod();
        }
        return ans;
    }, reset_sum);
    measure("set sum", [&] {
        for (auto x : qs) s.set(x.l, x.r);
        return s.all_prod();
    }, reset_sum);
    measure("add sum", [&] {
        for (auto x : qs) s.add(x.l, x.r);
        return s.all_prod();
    }, reset_sum);
    measure("set affine", [&] {
        for (auto x : qs) t.set(x.l, b[x.r % n]);
        return digest(t.all_prod());
    }, [&] { t = Composite(b); });
    Max m(a);
    measure("set max", [&] {
        for (auto x : qs) m.set(x.l, x.r);
        return m.all_prod();
    }, [&] { m = Max(a); });
    measure("mixed add/prod", [&] {
        ll ans = 0;
        for (auto x : qs) {
            if (x.limit & 1) s.add(x.l, x.r);
            else ans += s.prod(x.l, x.r);
        }
        return ans;
    }, reset_sum);
}
