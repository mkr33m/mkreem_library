#include "../DataStructure/SlopeTrick.hpp"
#include <algorithm>
#include <array>
#include <climits>
#include <cstdlib>
#include <random>

namespace {
void check(bool ok) { if (!ok) std::abort(); }

// 移動は最大 3。参照範囲を毎回 3 ずつ狭めても全折れ点を含む。
constexpr int steps = 32, B = 6 * steps + 8;
using Table = std::array<long long, 2 * B + 1>;

void verify(const SlopeTrick<>& f, const Table& v, int d) {
    const int e = 2 * B - d;
    const auto m = *std::min_element(v.begin() + d, v.begin() + e + 1);
    check(f.min_value() == m);
    check(int(f.size()) == v[d] - v[d + 1] + v[e] - v[e - 1]);
    int l = d, r = e;
    while (v[l] != m) ++l;
    while (v[r] != m) --r;
    const auto [lo, hi] = f.argmin();
    check(l == d ? !lo : lo == l - B);
    check(r == e ? !hi : hi == r - B);
    for (int i = d; i <= e; ++i) check(f.eval(i - B) == v[i]);
}

void random_operations(std::mt19937& rng) {
    SlopeTrick<> f[2];
    Table v[2]{};
    f[0].reserve(steps);
    verify(f[0], v[0], 0);
    for (int t = 1; t <= steps; ++t) {
        const int j = rng() % 2, k = j ^ 1, d = 3 * t, e = 2 * B - d;
        const int op = rng() % 12, a = int(rng() % 13) - 6;
        auto& s = f[j];
        auto& u = v[j];
        if (op <= 4) {
            if (op == 0) s.add_all(a);
            else if (op == 1) s.add_a_minus_x(a);
            else if (op == 2) s.add_x_minus_a(a);
            else s.add_abs(a);
            for (int i = d; i <= e; ++i) {
                const int z = i - B - a;
                u[i] += op == 0 ? a : op == 1 ? std::max(-z, 0)
                    : op == 2 ? std::max(z, 0) : std::abs(z);
            }
        } else if (op <= 7) {
            int l = a / 2, r = op == 5 ? l : int(rng() % 7) - 3;
            if (l > r) std::swap(l, r);
            if (op == 5) s.shift(l);
            else s.shift(l, r);
            const Table old = u;
            for (int i = d; i <= e; ++i)
                u[i] = *std::min_element(old.begin() + i - r, old.begin() + i - l + 1);
        } else if (op == 8) {
            s.prefix_min();
            for (int i = d + 1; i <= e; ++i) u[i] = std::min(u[i], u[i - 1]);
        } else if (op == 9) {
            s.suffix_min();
            for (int i = e - 1; i >= d; --i) u[i] = std::min(u[i], u[i + 1]);
        } else if (op == 10) {
            s.merge(f[k]);
            for (int i = d; i <= e; ++i) u[i] += v[k][i];
            v[k].fill(0);
        } else {
            s.clear();
            u.fill(0);
        }
        verify(s, u, d);
        if (op == 10) verify(f[k], v[k], d);
    }
}

// dp_i(x) = |x-a_i| + min_{|x-y|<=d_i} dp_{i-1}(y)
void bounded_dp(std::mt19937& rng) {
    SlopeTrick<> f;
    Table u{};
    for (int t = 1; t <= steps; ++t) {
        int a = int(rng() % 13) - 6, d = rng() % 4;
        f.shift(-d, d);
        f.add_abs(a);
        const Table old = u;
        for (int i = 3 * t; i <= 2 * B - 3 * t; ++i)
            u[i] = std::abs(i - B - a) + *std::min_element(old.begin() + i - d, old.begin() + i + d + 1);
        verify(f, u, 3 * t);
    }
}

// 優先順の列の先頭を進めた後、途中に割り込む値を入れてヒープ化する。
void monotone_then_random(std::mt19937& rng) {
    for (int sign : {-1, 1}) {
        SlopeTrick<> f;
        Table v{};
        for (int t = 0; t < 240; ++t) {
            const int a = sign * (t < 160 ? t : int(rng() % 160));
            f.add_abs(a);
            for (int x = -B; x <= B; ++x) v[x + B] += std::abs(x - a);
            if (t % 13 == 0 || t == 239) verify(f, v, 0);
        }
    }
}

// 片側に並べた折れ点を順に消費。途中で順序を崩す場合も調べる。
void ordered_hinges() {
    for (int s : {-1, 1}) for (bool interrupt : {false, true}) {
        SlopeTrick<> f;
        std::array<int, 257> keys{};
        for (int i = 0; i < int(keys.size()); ++i) {
            int a = i / 3;
            if (s > 0) f.add_x_minus_a(a);
            else f.add_a_minus_x(-a);
            keys[i] = a + 7;
        }
        f.shift(7 * s);
        long long m = 0;
        for (int t = 0; t < 270; ++t) {
            auto it = std::min_element(keys.begin(), keys.end());
            const auto [l, r] = f.argmin();
            check(s > 0 ? !l && r == *it : !r && l == -*it);
            const int u = interrupt && t == 113 ? 80 : 120;
            if (s > 0) { f.add_a_minus_x(u); f.suffix_min(); }
            else { f.add_x_minus_a(-u); f.prefix_min(); }
            m += std::max(0, u - *it);
            *it = std::max(u, *it);
            long long v = m;
            for (int a : keys) v += std::max(0, 99 - a);
            check(f.min_value() == m && f.size() == keys.size());
            check(f.eval(99 * s) == v);
        }
    }

    SlopeTrick<> f;
    for (int i = 0; i < 257; ++i) f.add_abs(0);
    f.shift(-3, 5);
    for (int i = 1; i <= 258; ++i) {
        f.add_abs(9);
        check(f.min_value() == 4LL * std::min(i, 257));
        check(f.size() == 2U * (257 + i));
        check(f.argmin().first == (i <= 257 ? 5 : 9));
        check(f.argmin().second == (i < 257 ? 5 : 9));
    }
}

// 絶対値だけで作った関数を、片側加算・マージに切り替える。
void paired_breakpoints(std::mt19937& rng) {
    for (int sign : {-1, 1}) for (bool sorted : {false, true}) {
        SlopeTrick<> f;
        Table v{};
        for (int i = 0; i < 257; ++i) {
            const int a = sign * (sorted ? i - 128 : int(rng() % 257) - 128);
            f.add_abs(a);
            for (int x = -B; x <= B; ++x) v[x + B] += std::abs(x - 3 - a);
        }
        f.shift(3);
        verify(f, v, 0);
        for (int s : {-1, 1}) {
            auto g = f;
            auto w = v;
            for (int a : {151, 112, 139, 151, 143}) {
                if (s > 0) g.add_a_minus_x(a);
                else g.add_x_minus_a(-a);
                for (int x = -B; x <= B; ++x) w[x + B] += std::max(0, a - s * x);
                verify(g, w, 0);
            }
            auto h = f;
            g.merge(h);
            for (int i = 0; i <= 2 * B; ++i) w[i] += v[i];
            verify(g, w, 0);
            verify(h, Table{}, 0);
        }
    }
}

// 同値の末尾を繰り返し補い、異なる値で中断してからマージする。
void repeated_tail() {
    SlopeTrick<> f;
    std::array<int, 65> keys{};
    for (int i = 0; i < 16; ++i) f.add_x_minus_a(keys[i] = i);
    long long m = 0;
    for (int a = 16; a < 65; ++a) {
        for (int j = 0; j < 12; ++j) {
            f.add_a_minus_x(a);
            f.suffix_min();
            auto it = std::min_element(keys.begin(), keys.begin() + a);
            m += std::max(0, a - *it);
            *it = std::max(a, *it);
        }
        f.add_x_minus_a(keys[a] = a + 1);
    }
    Table v{};
    for (int x = -B; x <= B; ++x) {
        v[x + B] = m;
        for (int a : keys) v[x + B] += std::max(0, x - a);
    }
    verify(f, v, 0);
    f.merge(f);
    for (auto& x : v) x *= 2;
    verify(f, v, 0);
}

void merge_boundaries() {
    for (int n : {127, 128, 129}) for (int d : {-3, 0, 3}) {
        SlopeTrick<> f, g;
        for (int i = 0; i < n; ++i) f.add_x_minus_a(0);
        for (int i = 0; i < 128; ++i) g.add_a_minus_x(0);
        f.shift(2);
        g.shift(2 + d);
        f.add_all(-5);
        g.add_all(7);
        Table v{};
        for (int x = -B; x <= B; ++x)
            v[x + B] = 2 + n * std::max(0, x - 2) + 128 * std::max(0, 2 + d - x);
        f.merge(g);
        verify(f, v, 0);
        verify(g, Table{}, 0);
    }

    SlopeTrick<> f, g;
    f.add_all(-5);
    f.merge(f);
    check(f.min_value() == -10 && !f.size());
    f.clear();
    for (int i = 0; i < 128; ++i) {
        f.add_x_minus_a(LLONG_MAX - 5);
        g.add_a_minus_x(LLONG_MAX - 4);
    }
    f.merge(g);
    check(f.min_value() == 128 && f.eval(LLONG_MAX - 6) == 256);

    f.clear();
    f.add_a_minus_x(-LLONG_MAX);
    f.shift(LLONG_MAX);
    check(f.eval(-2) == 2);
    f.clear();
    f.add_x_minus_a(-4);
    f.add_x_minus_a(LLONG_MAX);
    check(f.eval(-3) == 1);
    f.clear();
    f.add_all(-LLONG_MAX);
    f.add_a_minus_x(LLONG_MAX);
    f.add_a_minus_x(LLONG_MAX);
    check(f.eval(0) == LLONG_MAX);
}

void large_merge(std::mt19937& rng, int mode) {
    SlopeTrick<> f, g;
    for (int i = 0; i < 500; ++i) {
        auto& s = (rng() & 1) ? f : g;
        const int a = int(rng() % 101) - 50;
        if (mode == 1) s.add_a_minus_x(a);
        else if (mode == 2) s.add_x_minus_a(a);
        else s.add_abs(a);
    }
    f.shift(-10, 5);
    g.shift(3);
    f.add_all(-4);
    g.add_all(7);
    Table v{};
    for (int i = -B; i <= B; ++i) v[i + B] = f.eval(i) + g.eval(i);
    f.merge(g);
    verify(f, v, 0);
    verify(g, Table{}, 0);
    f.merge(f);
    for (auto& x : v) x *= 2;
    verify(f, v, 0);
    f.add_abs(17);
    for (int i = -B; i <= B; ++i) v[i + B] += std::abs(i - 17);
    verify(f, v, 0);
}
}

int main() {
    std::mt19937 rng(745103);
    for (int trial = 0; trial < 300; ++trial) random_operations(rng);
    for (int trial = 0; trial < 60; ++trial) bounded_dp(rng);
    monotone_then_random(rng);
    ordered_hinges();
    paired_breakpoints(rng);
    merge_boundaries();
    repeated_tail();
    for (int mode = 0; mode < 3; ++mode) large_merge(rng, mode);

    SlopeTrick<long long, __int128> wide;
    wide.add_abs(LLONG_MIN);
    const __int128 span = __int128(LLONG_MAX) - LLONG_MIN;
    check(wide.eval(LLONG_MAX) == span);
    wide.add_abs(LLONG_MAX);
    check(wide.min_value() == span && wide.eval(0) == span);
    check(wide.argmin().first == LLONG_MIN && wide.argmin().second == LLONG_MAX);
}
