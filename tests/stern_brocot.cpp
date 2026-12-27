#include "../Math/SternBrocot.hpp"
#include <cassert>
#include <limits>
#include <random>
#include <string>

using S = SternBrocot<int>;
using F = Fraction<int>;

// 小さい入力について左右に 1 辺ずつ進める。
static std::string brute_path(int a, int b) {
    std::string path;
    while (a != b) {
        if (a < b) path += 'L', b -= a;
        else path += 'R', a -= b;
    }
    return path;
}

static F mediant(F l, F r) {
    return F(l.num() + r.num(), l.den() + r.den());
}

static void check_tree() {
    S::Path path;
    for (int a = 1; a <= 30; ++a) for (int b = 1; b <= 30; ++b) {
        auto s = brute_path(a, b);
        S::encode(a, b, path);
        std::string got;
        for (auto [c, k] : path) {
            assert(k > 0 && (got.empty() || got.back() != c));
            got.append(k, c);
        }
        assert(s == got && S::depth(a, b) == int(s.size()));
        assert(S::decode(path) == F(a, b));
        assert(!S::ancestor(a, b, -1) && !S::ancestor(a, b, int(s.size()) + 1));
        F l = F(0), r = F::inf();
        int i = 0;
        for (char c : s) {
            F x = mediant(l, r);
            assert(S::ancestor(a, b, i++) == x);
            (c == 'L' ? r : l) = x;
        }
        assert(S::ancestor(a, b, i) == F(a, b));
        assert(S::range(a, b) == std::make_pair(l, r));
        for (int c = 1; c <= 10; ++c) for (int d = 1; d <= 10; ++d) {
            auto t = brute_path(c, d);
            int j = 0;
            while (j < int(std::min(s.size(), t.size())) && s[j] == t[j]) ++j;
            assert(S::lca(a, b, c, d) == S::ancestor(a, b, j));
        }
    }
}

static void check_bounds() {
    for (int a = 1; a <= 19; ++a) for (int b = 1; b <= 19; ++b)
    for (int p = 1; p <= 11; ++p) for (int q = 1; q <= 11; ++q) {
        F x(a, b), l(0), r = F::inf(), next = F::inf();
        for (int i = 1; i <= p; ++i) for (int j = 1; j <= q; ++j) {
            F v(i, j);
            if (v <= x) l = std::max(l, v);
            if (v >= x) r = std::min(r, v);
            if (v > x) next = std::min(next, v);
        }
        assert(S::approximate(a, b, p, q) == std::make_pair(l, r));
        auto pair = S::search(p, q, [&](int i, int j) {
            assert(1 <= i && i <= p && 1 <= j && j <= q);
            return i * b <= j * a;
        });
        assert(pair == std::make_pair(l, next));
    }
}

int main() {
    check_tree();
    check_bounds();
    using L = SternBrocot<long long>;
    using Q = Fraction<long long>;
    constexpr auto m = std::numeric_limits<long long>::max();
    assert(L::depth(1, m) == m - 1);
    assert(L::ancestor(m, 1, m - 2) == Q(m - 1));
    assert(L::decode(L::encode(m, m - 1)) == Q(m, m - 1));
    for (L::Path path : {L::Path{{'L', m}}, L::Path{{'R', m - 1}, {'L', m}}}) {
        try {
            L::decode(path);
            assert(false);
        } catch (const std::overflow_error&) {}
    }
    for (L::Path path : {L::Path{{'R', 0}}, L::Path{{'X', 1}}}) {
        try {
            L::decode(path);
            assert(false);
        } catch (const std::invalid_argument&) {}
    }
    assert(L::approximate(m - 1, m, m - 1) == std::make_pair(Q(m - 2, m - 1), Q(1)));
    assert(L::search(m, m, [](auto, auto) { return true; }) == std::make_pair(Q(m), Q::inf()));
    assert(L::search(m, m, [](auto, auto) { return false; }) == std::make_pair(Q(0), Q(1, m)));

    std::mt19937_64 rng(430895);
    for (int i = 0; i < 10000; ++i) {
        long long a = rng() % m + 1, b = rng() % m + 1;
        long long p = rng() % m + 1, q = rng() % m + 1;
        assert(L::decode(L::encode(a, b)) == Q(a, b));
        auto [l, r] = L::approximate(a, b, p, q);
        auto pair = L::search(p, q, [&](long long n, long long d) {
            return __int128_t(n) * b <= __int128_t(d) * a;
        });
        assert(pair.first == l && (l == r || pair.second == r));
        assert(l <= Q(a, b) && Q(a, b) <= r);
    }
}
