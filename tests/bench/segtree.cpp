// g++ -std=c++20 -O2 -DNDEBUG tests/bench/segtree.cpp -o /tmp/segtree-bench
// 旧版と比較するときは -DSEGTREE_HEADER='"/path/to/old/Segtree.hpp"' を追加。
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>
#ifndef SEGTREE_HEADER
#define SEGTREE_HEADER "../../DataStructure/Segtree.hpp"
#endif
#include SEGTREE_HEADER

using ll = long long;
ll sum(ll a, ll b) { return a + b; }
ll zero() { return 0; }
struct Affine { unsigned a, b; };
constexpr unsigned mod = 998244353;
Affine compose(Affine x, Affine y) {
    return {unsigned(std::uint64_t(x.a) * y.a % mod),
            unsigned((std::uint64_t(x.b) * y.a + y.b) % mod)};
}
Affine identity() { return {1, 0}; }
ll digest(ll x) { return x; }
ll digest(Affine x) { return x.a + ll(x.b); }

// クエリ生成を計測に含めず、3 回の中央値とチェックサムを出力する。
template <class F>
void measure(const char* name, F f) {
    double times[3];
    ll checksum = 0;
    for (auto& ms : times) {
        auto start = std::chrono::steady_clock::now();
        checksum = f();
        auto end = std::chrono::steady_clock::now();
        ms = std::chrono::duration<double, std::milli>(end - start).count();
    }
    std::sort(times, times + 3);
    std::printf("%-18s %9.2f ms %lld\n", name, times[1], checksum);
}

int main() {
    constexpr int n = 200000, q = 1000000;
    std::mt19937 rng(123);
    std::vector<ll> a(n);
    std::vector<Affine> b(n);
    for (int i = 0; i < n; ++i) { a[i] = rng() % 1000; b[i] = {unsigned(rng() % mod), unsigned(rng() % mod)}; }
    struct Query { int l, r; ll limit; };
    std::vector<Query> qs(q);
    for (auto& x : qs) {
        x.l = rng() % n; x.r = rng() % (n + 1); x.limit = rng() % (n * 500);
        if (x.l > x.r) std::swap(x.l, x.r);
    }
    Segtree<ll, sum, zero> s(a);
    Segtree<Affine, compose, identity> t(b);
    measure("build sum x100", [&] { ll ans = 0; for (int i = 0; i < 100; ++i) { Segtree<ll, sum, zero> z(a); ans += z.all_prod(); } return ans; });
    measure("build affine x100", [&] { ll ans = 0; for (int i = 0; i < 100; ++i) { Segtree<Affine, compose, identity> z(b); ans += digest(z.all_prod()); } return ans; });
    measure("prod sum", [&] { ll ans = 0; for (auto x : qs) ans += s.prod(x.l, x.r); return ans; });
    measure("prod affine", [&] { ll ans = 0; for (auto x : qs) ans += digest(t.prod(x.l, x.r)); return ans; });
    measure("prod short", [&] { ll ans = 0; for (auto x : qs) ans += s.prod(x.l, std::min(n, x.l + 1 + x.r % 32)); return ans; });
    measure("set+all_prod", [&] { ll ans = 0; for (auto x : qs) { s.set(x.l, x.r); ans += s.all_prod(); } return ans; });
    s = Segtree<ll, sum, zero>(a);
    measure("max_right", [&] { ll ans = 0; for (auto x : qs) ans += s.max_right(x.l, [&](ll y) { return y <= x.limit; }); return ans; });
    measure("min_left", [&] { ll ans = 0; for (auto x : qs) ans += s.min_left(x.r, [&](ll y) { return y <= x.limit; }); return ans; });
    measure("set sum", [&] { for (auto x : qs) s.set(x.l, x.r); return s.all_prod(); });
    measure("set affine", [&] { for (auto x : qs) t.set(x.l, b[x.r % n]); return digest(t.all_prod()); });
}
