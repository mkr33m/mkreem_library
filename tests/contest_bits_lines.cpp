#include "../DataStructure/ConvexHullTrick.hpp"
#include "../DataStructure/DynamicBitset.hpp"
#include "../DataStructure/LiChaoTree.hpp"
#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <random>

namespace {
std::mt19937_64 rng(928473);
int random_int(int n) { return int(rng() % n); }

void check(bool ok, int line) {
    if (ok) return;
    std::fprintf(stderr, "contest_bits_lines.cpp:%d\n", line);
    std::abort();
}
#define REQUIRE(condition) check((condition), __LINE__)

template<class Error, class F>
void throws(F f) {
    try {
        f();
    } catch (const Error&) {
        return;
    }
    REQUIRE(false);
}

using Bits = std::vector<int>;

void verify(const DynamicBitset& x, const Bits& v) {
    int n = int(v.size());
    REQUIRE(x.size() == n && x.empty() == v.empty());
    Bits expect, actual;
    for (int i = 0; i < n; ++i) {
        REQUIRE(x[i] == v[i]);
        if (v[i]) expect.push_back(i);
    }
    x.for_each_set_bit([&](int i) { actual.push_back(i); });
    REQUIRE(actual == expect);
    REQUIRE(x.count() == int(expect.size()) && x.count(0, n) == x.count());
    REQUIRE(x.any() == !expect.empty() && x.none() == expect.empty());
    REQUIRE(x.all_set() == (x.count() == n));
    REQUIRE(x.find_first() == (expect.empty() ? -1 : expect.front()));
    REQUIRE(x.find_last() == (expect.empty() ? -1 : expect.back()));
    REQUIRE(x.find_next(INT_MIN) == x.find_first() && x.find_prev(INT_MAX) == x.find_last());
    int p = -1;
    for (int k : expect) {
        REQUIRE(x.find_next(p) == k);
        REQUIRE(x.find_prev(k) == p);
        p = k;
    }
    REQUIRE(x.find_next(p) == -1 && x.find_prev(n) == p);
}

void test_bits() {
    throws<std::length_error>([] { DynamicBitset bad(-1); });
    throws<std::invalid_argument>([] { DynamicBitset(1) ^= DynamicBitset(2); });
    for (int n : {0, 1, 2, 7, 31, 63, 64, 65, 126, 127, 128, 129, 193, 513}) {
        DynamicBitset x(n, true);
        verify(x, Bits(n, 1));
        verify(x.flip(), Bits(n));
        verify(x.set(), Bits(n, 1));
        verify(x.reset(), Bits(n));
        Bits v(n);
        for (int q = 0; q < 300; ++q) {
            int l = random_int(n + 1), r = random_int(n + 1);
            if (r < l) std::swap(l, r);
            const int op = random_int(11);
            if (op < 3) {
                if (op == 0) x.set(l, r);
                if (op == 1) x.reset(l, r);
                if (op == 2) x.flip(l, r);
                for (int i = l; i < r; ++i) v[i] = op == 2 ? !v[i] : !op;
            } else if (op < 7 && n) {
                int i = random_int(n), j = random_int(n);
                if (op == 3) { x[i] = x[j]; v[i] = v[j]; }
                if (op == 4) { x.flip(i); v[i] ^= 1; }
                if (op == 5) { x.set(i, bool(v[j])); v[i] = v[j]; }
                if (op == 6) { x.set(i).reset(j); v[i] = 1; v[j] = 0; }
            } else if (op < 9) {
                DynamicBitset y(n);
                Bits b(n), c(n), d(n), e(n);
                for (int i = 0; i < n; ++i) {
                    int t = random_int(2);
                    y[i] = t;
                    b[i] = v[i] & t;
                    c[i] = v[i] | t;
                    d[i] = v[i] ^ t;
                    e[i] = !v[i];
                }
                verify(x & y, b);
                verify(x | y, c);
                verify(x ^ y, d);
                verify(~x, e);
                REQUIRE(x.count_and(y) == (x & y).count());
                REQUIRE(x.intersects(y) == (x & y).any());
                REQUIRE((x ^ y ^ y) == x && (~x != x) == (n != 0));
                if (n) x ^= y, v = d;
            } else {
                int m = random_int(550);
                bool fill = random_int(2);
                x.resize(m, fill);
                v.resize(m, fill);
                verify(x, v);
                x.resize(n, fill);
                v.resize(n, fill);
            }
            REQUIRE(x.count(l, r) == std::accumulate(v.begin() + l, v.begin() + r, 0));
            verify(x, v);
            if (q % 13 == 0) {
                for (int s : {0, 1, 2, 63, 64, 65, 127, 128, n, n + 1, random_int(300)}) {
                    Bits left(n), right(n);
                    for (int i = s; i < n; ++i) left[i] = v[i - s], right[i - s] = v[i];
                    verify(x << s, left);
                    verify(x >> s, right);
                    for (int i = 0; i < n; ++i) left[i] |= v[i], right[i] |= v[i];
                    verify(DynamicBitset(x).shift_or(s), left);
                    verify(DynamicBitset(x).shift_or_right(s), right);
                }
            }
        }
        DynamicBitset y(std::move(x));
        verify(x, {});
        verify(y, v);
        x = std::move(y);
        verify(y, {});
        verify(x, v);
        REQUIRE((x >> std::size_t(-1)).none());
    }
}

using I = long long;
using Answer = std::pair<__int128_t, int>;
using Maybe = std::optional<Answer>;
struct Line {
    I a, b;
    int id;
    bool segment = false;
    I l = 0, r = 0;
};

template<bool Min>
Maybe brute(const std::vector<Line>& lines, I x) {
    Maybe ans;
    for (const auto& f : lines) {
        if (f.segment && !(f.l <= x && x < f.r)) continue;
        Answer y{__int128_t(f.a) * x + f.b, f.id};
        if (!ans || (Min ? y.first < ans->first : y.first > ans->first)
            || (y.first == ans->first && y.second < ans->second)) ans = y;
    }
    return ans;
}

const std::vector<I> edges{LLONG_MIN, LLONG_MIN + 1, -4, -1, 0, 1, 5, LLONG_MAX - 1, LLONG_MAX};

I number(int mode) {
    if (mode == 0) return random_int(11) - 5;
    if (mode == 1) return edges[random_int(int(edges.size()))];
    return I(rng());
}

template<bool Min>
void test_hull() {
    using Hull = ConvexHullTrick<I, Min>;
    Hull h;
    REQUIRE(!h.query(0) && !h.query_increasing(0) && !h.query_decreasing(0));
    REQUIRE(h.add_line(0, 1) == 0 && h.add_line(2, -1) == 1);
    throws<std::invalid_argument>([&] { h.add_line(1, 0); });
    h.clear();
    REQUIRE(h.empty());
    // 全直線が x=0 で競合し、交点でだけ中央の直線が勝つ。
    for (int i = -10; i <= 10; ++i) h.add_line(i, 0, i * i);
    REQUIRE(h.query(0)->second == 0);
    for (int q = 0; q < 400; ++q) {
        Hull full, inc, dec;
        std::vector<I> a(40), xs(40);
        for (auto& v : a) v = number(q % 3);
        for (auto& v : xs) v = number(q % 3);
        std::sort(a.begin(), a.end());
        std::sort(xs.begin(), xs.end());
        if (q % 2) std::reverse(a.begin(), a.end());
        std::vector<Line> lines;
        for (int i = 0; i < 40; ++i) {
            Line f{a[i], q % 7 == 0 ? 0 : number(q % 3), random_int(15)};
            lines.push_back(f);
            for (Hull* p : {&full, &inc, &dec}) p->add_line(f.a, f.b, f.id);
            for (I x : edges) REQUIRE(full.query(x) == brute<Min>(lines, x));
            const I x = number(q % 3);
            REQUIRE(full.query(x) == brute<Min>(lines, x));
            REQUIRE(inc.query_increasing(xs[i]) == brute<Min>(lines, xs[i]));
            REQUIRE(dec.query_decreasing(xs[39 - i]) == brute<Min>(lines, xs[39 - i]));
        }
    }
}

template<bool Min>
void test_li_chao() {
    using Tree = LiChaoTree<I, Min>;
    Tree empty(1, 1);
    REQUIRE(empty.add_line(2, 3) == 0 && !empty.query(1));
    throws<std::invalid_argument>([] { Tree bad(2, 1); });
    throws<std::invalid_argument>([&] { empty.add_segment(3, -2, 0, 0); });
    Tree compressed(std::vector<I>{7, 7, 1, 2});
    REQUIRE(compressed.add_segment(1, 1, 0, 0) == 0 && compressed.empty());
    REQUIRE(compressed.add_line(1, 2) == 1);
    REQUIRE(!compressed.query(0) && !compressed.query(3) && !compressed.query(8));
    REQUIRE(compressed.query(1)->first == 3 && compressed.query(7)->second == 1);
    compressed.clear();
    REQUIRE(!compressed.query(1) && compressed.node_count() == 0);
    REQUIRE(compressed.add_line(1, 2) == 0);
    for (int q = 0; q < 180; ++q) {
        std::vector<I> xs = edges;
        for (int i = 0; i < 12; ++i) xs.push_back(number(q % 3));
        Tree sparse(LLONG_MIN, LLONG_MAX), dense(xs);
        dense.reserve(2 * xs.size());
        std::vector<Line> lines;
        for (int i = 0; i < 35; ++i) {
            Line f{number(q % 3), number(q % 3), random_int(10), bool(i % 4), number(q % 3), number(q % 3)};
            if (f.r < f.l) std::swap(f.l, f.r);
            lines.push_back(f);
            for (Tree* t : {&sparse, &dense}) {
                if (f.segment) t->add_segment(f.l, f.r, f.a, f.b, f.id);
                else t->add_line(f.a, f.b, f.id);
            }
            for (I x : xs) {
                Maybe ans = brute<Min>(lines, x);
                REQUIRE(dense.query(x) == ans);
                if (x == LLONG_MAX) ans.reset();
                REQUIRE(sparse.query(x) == ans);
            }
        }
    }
}
} // namespace

int main() {
    DynamicBitset a(8, true), b(8);
    std::vector<bool> flags{false, true};
    a.set(4, b[2]).set(5, flags[0]).set(6, a[4]);
    REQUIRE(a.count() == 5 && a.count(4, 7) == 0);
    a.set(5, flags[1]).set(4, a[5]).set(6, 7);
    REQUIRE(a.all_set());
    test_bits();
    test_hull<true>();
    test_hull<false>();
    test_li_chao<true>();
    test_li_chao<false>();
}
