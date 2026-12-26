#include "../DataStructure/LazySegtree_arith.hpp"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

namespace {
using Tree = arith::LazySegtree_arith<ll>;

void check(arith::S got, arith::S want) {
    if (got.l != want.l || got.r != want.r || got.sum != want.sum ||
        got.min != want.min || got.max != want.max)
        throw std::runtime_error("arithmetic assignment mismatch");
}

arith::S brute(const std::vector<ll>& a, int l, int r) {
    if (l == r) return arith::e();
    arith::S s{a[l], a[l], 0, l, r};
    for (int i = l; i < r; ++i) {
        s.sum += a[i];
        s.min = std::min(s.min, a[i]);
        s.max = std::max(s.max, a[i]);
    }
    return s;
}

void boundaries() {
    check(arith::mapping({0, 5}, arith::e()), arith::e());
    const arith::S empty{4, -3, 1, 5, 5};
    check(arith::mapping({-2, 7}, empty), empty);
    // 添字の和と定数項に係数を掛けた値はそれぞれ ll に収まらない。
    constexpr int l = 1 << 28, r = 1 << 29;
    for (ll a : {-240, 240}) {
        const ll b = 7 - a * (l + r - 1) / 2;
        const ll radius = 120LL * (r - l - 1);
        check(arith::mapping({a, b}, {0, 0, 0, l, r}),
              {7 + radius, 7 - radius, 7LL * (r - l), l, r});
    }

    Tree t(16);
    t.apply(0, 8, {0, -LLINF});
    check(t.prod(0, 8), {-LLINF, -LLINF, -8 * LLINF, 0, 8});
    t.apply(0, 9, {-1, LLINF});
    t.apply_idx(1, 7, {LLINF, -5});
    check(t.prod(0, 9), {LLINF, LLINF - 8, 9 * (LLINF - 4), 0, 9});
    t.apply(0, 16, {0, 0});
    // a*l が ll を超えても、変換後の切片・各項・区間和は収まる。
    t.apply(10, 11, {LLINF - 1, LLINF});
    check(t.get(10), {LLINF, LLINF, LLINF, 10, 11});
    t.apply_idx(10, 11, {-LLINF, LLONG_MAX});
    const ll x = (ll)((__int128)LLONG_MAX - (__int128)10 * LLINF);
    check(t.all_prod(), {0, x, x, 0, 16});
}

void randomized() {
    std::mt19937 rng(287149);
    for (int n : {0, 1, 2, 3, 7, 8, 9, 31, 32, 33, 127, 128, 129}) {
        std::vector<ll> a(n);
        for (ll& x : a) x = int(rng() % 201) - 100;
        Tree t(a);
        for (int step = 0; step < 2000; ++step) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) std::swap(l, r);
            if (step % 17 == 0) l = 0, r = n;
            if (step % 3 == 0) {
                check(t.prod(l, r), brute(a, l, r));
                continue;
            }
            arith::F f{int(rng() % 200001) - 100000, int(rng() % 200001) - 100000};
            if (step % 4 == 0) f.a = 0;
            if (step % 11 == 0) f.a = LLINF;
            const bool relative = step % 3 == 1;
            if (relative) t.apply(l, r, f);
            else t.apply_idx(l, r, f);
            if (f.a != LLINF) {
                for (int i = l; i < r; ++i) a[i] = f.a * (relative ? i - l : i) + f.b;
            }
            check(t.all_prod(), brute(a, 0, n));
        }
        for (int i = 0; i < n; ++i) check(t.get(i), brute(a, i, i + 1));
    }
}

struct Query {
    int type, l, r;
    arith::F f;
};

// Compile both versions with -std=c++17 -O3 -DNDEBUG -Iac-library.
// Compare --replay checksums before alternating old/new --bench runs.
void replay(const std::string& mode, bool timed) {
    constexpr int n = 100000, q = 200000;
    std::mt19937 rng(315723);
    std::vector<Query> queries(q);
    for (auto& x : queries) {
        int l = rng() % n, r = rng() % n;
        if (l > r) std::swap(l, r);
        if (mode == "short") r = std::min(r, l + 63);
        const unsigned op = rng() % 8;
        int slope = int(rng() % 200) - 100;
        if (slope >= 0) ++slope;
        if (mode == "constant" || (mode == "mixed" && op < 2)) slope = 0;
        x = {op < 4 ? int(op % 2) : 2, l, r + 1, {slope, int(rng() % 200001) - 100000}};
    }
    Tree t(n);
    std::uint64_t checksum = 0;
    using Clock = std::chrono::steady_clock;
    const auto start = timed ? Clock::now() : Clock::time_point{};
    for (const auto& x : queries) {
        if (x.type == 0) t.apply(x.l, x.r, x.f);
        else if (x.type == 1) t.apply_idx(x.l, x.r, x.f);
        else {
            const auto s = t.prod(x.l, x.r);
            checksum = checksum * 31 + s.sum + 3 * s.min + 5 * s.max;
        }
    }
    if (timed) {
        const auto elapsed = Clock::now() - start;
        std::cout << std::chrono::duration<double, std::milli>(elapsed).count() << " ms ";
    }
    std::cout << mode << " checksum=" << checksum << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        boundaries();
        randomized();
    } else if (argc == 2 && (std::string(argv[1]) == "--replay" || std::string(argv[1]) == "--bench")) {
        for (const char* mode : {"progression", "constant", "mixed", "short"})
            replay(mode, std::string(argv[1]) == "--bench");
    } else {
        return 1;
    }
}
