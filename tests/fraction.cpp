#include "Math/Fraction.hpp"
#include "ac-library/atcoder/modint.hpp"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cmath>
#include <limits>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

using Wide = __int128_t;
using F = Fraction<long long>;

static_assert(compare_fraction(LLONG_MIN, -1, LLONG_MAX, 1) == 1);
static_assert(fraction_less(1, -3, 0, 1));
static_assert(FractionLess{}(Fraction<int>(1, 2), F(LLONG_MAX / 2 + 1, LLONG_MAX)));
static_assert(FractionLess{}(F(LLONG_MAX), std::pair{LLONG_MIN, -1}));
static_assert(FractionLess{}(std::pair{1, -2LL}, Fraction<int>(0)));
static_assert(!FractionLess{}(F::inf(), std::pair{2, 0}));
static_assert(F(-6, -8) + F(1, 4) == 1);
static_assert(F(-2, 3).pow(-3) == F(-27, 8));
static_assert(F(-7, 3).floor() == -3 && F(-7, 3).ceil() == -2);
static_assert(F(355, 113).limit_denominator(100) == F(311, 99));
static_assert(F(LLONG_MIN, LLONG_MIN).is_integer() && F::inf() > LLONG_MAX);

template<class E, class Op>
void throws(Op op) {
    try {
        op();
        assert(false);
    } catch (const E&) {}
}

Wide magnitude(Wide n) { return n < 0 ? -n : n; }

// 演算ごとに生の分子・分母を 128 bit で計算し、最後に 1 回だけ約分。
template<class T, class Op>
void exact(Wide n, Wide d, Op op) {
    if (d < 0) n = -n, d = -d;
    Wide a = magnitude(n), b = d;
    while (b) {
        Wide r = a % b;
        a = b;
        b = r;
    }
    n /= a;
    d /= a;
    if (n < std::numeric_limits<T>::min() || n > std::numeric_limits<T>::max()
        || d > std::numeric_limits<T>::max()) {
        throws<std::overflow_error>(op);
    } else {
        Fraction<T> x = op();
        assert(x.num() == n && x.den() == d);
    }
}

template<class T>
void arithmetic(std::mt19937_64& rng) {
    using Q = Fraction<T>;
    constexpr T lo = std::numeric_limits<T>::min(), hi = std::numeric_limits<T>::max();
    assert(Q() == 0 && Q(0, lo).den() == 1 && Q(lo, lo) == 1);
    assert(Q(lo, -2) == -(lo / 2));
    assert(Q(2, lo) == Q(-1, -(lo / 2)));
    assert(Q(lo) - Q(lo) == 0 && Q(lo) / Q(lo) == 1);
    assert(Q(hi, 2) + Q(hi, 2) == hi);
    assert(Q(lo, hi) * Q(hi, 2) == lo / 2);
    assert(Q(hi, hi - 1) * Q(hi - 1, hi) == 1);
    assert(Q(hi, hi - 1) < Q(hi - 1, hi - 2));
    assert(Q(lo, hi).floor() == -2 && Q(lo, hi).ceil() == -1);
    assert(Q(lo, hi).round() == -1 && Q(lo).trunc() == lo);
    assert(Q(hi, 2).round() == hi / 2 + 1);
    assert(Q(-hi, 2).round() == -hi / 2 - 1);
    assert(Q(-1).pow(LLONG_MIN) == 1);
    throws<std::overflow_error>([=] { return Q(1, lo); });
    throws<std::overflow_error>([=] { return Q(lo, -1); });
    throws<std::overflow_error>([=] { return -Q(lo); });
    throws<std::overflow_error>([=] { return Q(lo).abs(); });
    throws<std::overflow_error>([=] { return Q(lo).inv(); });
    throws<std::overflow_error>([=] { return Q(hi) + 1; });
    throws<std::overflow_error>([=] { return Q(lo) - 1; });
    throws<std::overflow_error>([=] { return Q(1, hi) * Q(1, 2); });
    throws<std::overflow_error>([=] { return Q(lo) / -1; });
    throws<std::overflow_error>([=] { return Q(hi).pow(2); });

    for (int i = 0; i < 10000; ++i) {
        auto sample = [&]() -> T {
            return i < 9500 ? T(int(rng() % 20001) - 10000) : T(rng());
        };
        T p = sample(), q = sample(), r = sample(), s = sample();
        if (!q || !s || q == lo || s == lo || p == lo || r == lo) continue;
        Q x(p, q), y(r, s);
        Wide a = p, b = q, c = r, d = s;
        if (b < 0) a = -a, b = -b;
        if (d < 0) c = -c, d = -d;
        exact<T>(a, b, [&] { return x; });
        exact<T>(a*d + b*c, b*d, [&] { return x + y; });
        exact<T>(a*d - b*c, b*d, [&] { return x - y; });
        exact<T>(a*c, b*d, [&] { return x * y; });
        if (c) exact<T>(a*d, b*c, [&] { return x / y; });
        assert((x < y) == (a*d < b*c) && (x == y) == (a*d == b*c));
        assert((x >= y) == (a*d >= b*c) && (x != y) == (a*d != b*c));
        assert(x.sign() == (a > 0) - (a < 0));
        assert(x.trunc() == a / b);
        assert(x.floor() == a / b - (a % b < 0));
        assert(x.ceil() == a / b + (a % b > 0));
        assert(x.round() == (a + x.sign() * (b / 2)) / b);
        assert(Q::from_continued_fraction(x.continued_fraction()) == x);
    }
}

void approximation() {
    assert(F(415, 93).continued_fraction() == std::vector<long long>({4, 2, 6, 7}));
    assert(F(-7, 3).continued_fraction() == std::vector<long long>({-3, 1, 2}));
    assert(F(1, 2).limit_denominator(1) == 0);
    assert(F(-1, 2).limit_denominator(1) == -1);
    assert(F::parse("0.45").limit_denominator(5, true) == F(2, 5));
    assert(F::parse("0.45").limit_denominator(5, false) == F(1, 2));
    assert(F::parse("-0.45").limit_denominator(5, true) == F(-1, 2));
    assert(F(LLONG_MIN, LLONG_MAX).limit_denominator(LLONG_MAX - 1) == F(-LLONG_MAX, LLONG_MAX - 1));
    assert(F(LLONG_MIN).limit_denominator(1) == LLONG_MIN);
    assert(F(LLONG_MIN, LLONG_MAX).limit_denominator(1) == -1);
    assert(F(LLONG_MAX, LLONG_MAX - 1).limit_denominator(LLONG_MAX - 2) == F(LLONG_MAX - 1, LLONG_MAX - 2));
    throws<std::invalid_argument>([] { return F(1, 2).limit_denominator(0); });
    throws<std::invalid_argument>([] { return F::from_continued_fraction({}); });
    throws<std::invalid_argument>([] { return F::from_continued_fraction({-1, 0}); });
    throws<std::overflow_error>([] { return F::from_continued_fraction({LLONG_MAX, 1}); });
    // 各分母で分子を切り捨て・切り上げた候補を全列挙。等距離なら先着順。
    for (int n = -45; n <= 45; ++n) {
        for (int d = 1; d <= 35; ++d) {
            int best_p = 0, best_q = 1, error = std::abs(n);
            for (int q = 1; q <= 35; ++q) {
                int low = n * q / d - (n * q % d < 0);
                for (int p : {low, low + 1}) {
                    int e = std::abs(n * q - p * d);
                    if (e * best_q < error * q || (e == error && q == best_q && p < best_p)) {
                        best_p = p;
                        best_q = q;
                        error = e;
                    }
                }
                F x = F(n, d).limit_denominator(q);
                assert(x.num() == best_p && x.den() == best_q);
            }
        }
    }
}

template<class T>
void ordering(std::mt19937_64& rng) {
    using P = std::pair<T, T>;
    constexpr T lo = std::numeric_limits<T>::min(), hi = std::numeric_limits<T>::max();
    auto cmp = [](P x, P y) {
        Wide a = x.first, b = x.second, c = y.first, d = y.second;
        if (!b || !d) {
            int s = !b ? (a > 0 ? 1 : -1) : 0;
            int t = !d ? (c > 0 ? 1 : -1) : 0;
            return (s > t) - (s < t);
        }
        if (b < 0) a = -a, b = -b;
        if (d < 0) c = -c, d = -d;
        return (a*d > b*c) - (a*d < b*c);
    };
    std::vector<P> v;
    std::vector<T> special{lo, lo + 1, -2, -1, 0, 1, 2, hi - 1, hi};
    for (T a : special) for (T b : special) if (a || b) v.emplace_back(a, b);
    for (auto x : v) for (auto y : v) {
        int c = cmp(x, y);
        assert(compare_fraction(x.first, x.second, y.first, y.second) == c);
        assert(fraction_less(x.first, x.second, y.first, y.second) == (c < 0));
        assert(FractionLess{}(x, y) == (c < 0));
    }
    auto check = [&] {
        std::vector<int> ord(v.size());
        std::iota(ord.begin(), ord.end(), 0);
        std::stable_sort(ord.begin(), ord.end(), [&](int i, int j) { return cmp(v[i], v[j]) < 0; });
        assert(fraction_argsort(v) == ord);
        auto w = v;
        sort_fractions(w);
        assert(w.size() == v.size());
        for (std::size_t i = 0; i < w.size(); ++i) assert(w[i] == v[ord[i]]);
        std::stable_sort(ord.begin(), ord.end(), [&](int i, int j) { return cmp(v[i], v[j]) > 0; });
        assert(fraction_argsort(v, true) == ord);
        w = v;
        sort_fractions(w, true);
        assert(w.size() == v.size());
        for (std::size_t i = 0; i < w.size(); ++i) assert(w[i] == v[ord[i]]);
    };
    check();
    for (int k = 1; k < std::numeric_limits<T>::digits; ++k) {
        T h = T(1) << k;
        for (T a : special) v.emplace_back(a, h), v.emplace_back(-h, a);
    }
    check();
    v.emplace_back(0, 0);
    throws<std::domain_error>([&] { return fraction_argsort(v); });
    v.assign(1, {0, 0});
    throws<std::domain_error>([&] { return fraction_argsort(v); });
    v.clear();
    check();
    for (int i = 0; i < 50000; ++i) {
        T a = T(rng()), b = T(rng());
        if (a || b) v.emplace_back(a, b);
    }
    check();
    // 先頭だけが同値でも、残りの符号・無限大・極値を正しく扱えるか。
    v.insert(v.begin(), 16, {hi, lo});
    for (T a : special) for (T b : special) if (a || b) v.emplace_back(a, b);
    check();
    v.clear();
    for (int i = 1; i <= 40000; ++i) {
        v.emplace_back(hi - i, hi - i + 1);
        v.emplace_back(-i, -i);
    }
    std::shuffle(v.begin(), v.end(), rng);
    check();
}

template<class T>
void fraction_ordering(std::mt19937_64& rng) {
    using Q = Fraction<T>;
    constexpr T lo = std::numeric_limits<T>::min(), hi = std::numeric_limits<T>::max();
    auto check = [](const std::vector<Q>& v) {
        for (bool desc : {false, true}) {
            std::vector<int> ord(v.size());
            std::iota(ord.begin(), ord.end(), 0);
            std::stable_sort(ord.begin(), ord.end(), [&](int i, int j) {
                return desc ? v[j] < v[i] : v[i] < v[j];
            });
            assert(fraction_argsort(v, desc) == ord);
            auto w = v;
            sort_fractions(w, desc);
            assert(w.size() == ord.size());
            for (std::size_t i = 0; i < ord.size(); ++i) assert(w[i] == v[ord[i]]);
        }
    };
    check({});
    check({Q::inf()});
    std::vector<Q> v{Q(lo), Q(hi), Q(hi, hi - 1), Q(lo, hi), Q::inf(), -Q::inf(),
                     Q(0), Q(-1, -2), Q(2, 4)};
    for (int i = 0; i < 248; ++i) v.emplace_back(i % 13 - 6, i % 17 + 1);
    for (int n : {257, 256, 255}) {
        v.resize(n);
        std::shuffle(v.begin(), v.end(), rng);
        check(v);
    }
    // 先頭 16 個を同値にして、基準値との差からキーを作る経路を通す。
    v.assign(16, Q(1));
    for (int i = 1; i <= 2000; ++i) v.emplace_back(hi - i, hi - i + 1);
    v.push_back(Q::inf());
    v.push_back(-Q::inf());
    std::shuffle(v.begin() + 16, v.end(), rng);
    check(v);
    std::sort(v.begin(), v.end(), FractionLess{});
    assert(std::is_sorted(v.begin(), v.end()));
    check(v);
    assert(fraction_argsort(v) == fraction_argsort(v, false));
    const auto expected = v;
    std::reverse(v.begin(), v.end());
    sort_fractions(v);
    assert(v == expected);
}

int main() {
    assert((fraction_argsort<int>({{2, 3}, {1, 2}}) == std::vector<int>{1, 0}));
    std::vector<Fraction<int>> fractions{{2, 3}, {1, 2}};
    assert((fraction_argsort<int>(fractions) == std::vector<int>{1, 0}));
    sort_fractions<int>(fractions);
    assert(fractions.front() == Fraction<int>(1, 2));

    std::mt19937_64 rng(123456789);
    arithmetic<int>(rng);
    arithmetic<long long>(rng);
    ordering<int>(rng);
    ordering<long long>(rng);
    fraction_ordering<int>(rng);
    fraction_ordering<long long>(rng);
    approximation();

    F x(2, 3);
    assert(F::raw(2, 3) == x && F::raw(LLONG_MIN, 1) == LLONG_MIN);
    using Mint = atcoder::modint998244353;
    assert(F(-2, 3).to_mod<Mint>() * 3 == Mint(-2));
    assert(F(LLONG_MIN, LLONG_MAX).to_mod<Mint>() * Mint(LLONG_MAX) == Mint(LLONG_MIN));
    assert(1 + x == F(5, 3) && 2 - x == F(4, 3) && 3 * x == 2 && 2 / x == 3);
    assert(0 < x && x <= 1 && 1 > x && x != 1 && 0 == F());
    assert(x.pow(-3) == F(27, 8) && x.pow(0) == 1 && (-x).abs() == x);
    assert(static_cast<long double>(x) == 2.0L / 3);
    x += x;
    x *= x;
    assert(x == F(16, 9));
    x /= x;
    x -= x;
    assert(x == 0);
    F inf = F::inf();
    assert(inf.is_inf() && !inf.is_finite() && x.is_finite());
    assert(inf == F(42, 0) && -inf == F(-42, 0));
    assert(-inf < LLONG_MIN && inf > LLONG_MAX && inf > -inf);
    assert(F().inv() == inf && inf.inv() == 0);
    assert(inf + 5 == inf && -inf - inf == -inf && -3 * inf == -inf);
    assert(-3 / inf == 0 && -3 / F() == -inf);
    throws<std::domain_error>([] { return F(0, 0); });
    throws<std::domain_error>([] { return compare_fraction(0, 0, 1, 2); });
    throws<std::domain_error>([] { return fraction_less(1, 2, 0, 0); });
    throws<std::domain_error>([] { return FractionLess{}(F(1), std::pair{0, 0}); });
    throws<std::domain_error>([] { return FractionLess{}(std::pair{0, 0}, F::inf()); });
    throws<std::domain_error>([] { return F() / F(); });
    throws<std::domain_error>([&] { return inf - inf; });
    throws<std::domain_error>([&] { return inf / inf; });
    throws<std::domain_error>([&] { return inf * 0; });
    throws<std::domain_error>([&] { return inf.floor(); });
    throws<std::domain_error>([&] { return inf.limit_denominator(5); });
    throws<std::overflow_error>([] { return Fraction<int>(LLONG_MAX); });
    throws<std::overflow_error>([] { return F(ULLONG_MAX); });
    assert(F::parse("+17") == 17 && F::parse("6/-8") == F(-3, 4));
    assert(F::parse("-9223372036854775808.00") == LLONG_MIN);
    assert(F::parse("+.5") == F(1, 2) && F::parse("1.") == 1);
    assert(F::parse("-001.2500") == F(-5, 4));
    assert(F::parse("0.000000000000000001000") == F(1, 1000000000000000000LL));
    for (const char* bad : {"", "+", ".", "-.", "1.2.3", "0.123456789012345678x", "2/3/4", "1e2", "1.5/2"}) {
        throws<std::invalid_argument>([&] { return F::parse(bad); });
    }
    throws<std::invalid_argument>([] { return F::parse("x/9223372036854775808"); });
    throws<std::overflow_error>([] { return F::parse("9223372036854775808/x"); });
    throws<std::overflow_error>([] { return F::parse("9223372036854775808"); });
    throws<std::overflow_error>([] { return F::parse("0.0000000000000000001"); });
    std::stringstream io("-6/8 2 7/-5");
    F a, b, c;
    io >> a >> b >> c;
    assert(a == F(-3, 4) && b == 2 && c == F(-7, 5));
    std::stringstream out;
    out << a;
    assert(out.str() == "-3/4");
    std::istringstream decimals("-.75 +2. 0.125");
    decimals >> a >> b >> c;
    assert(!decimals.fail() && a == F(-3, 4) && b == 2 && c == F(1, 8));
    for (const char* bad : {"0/0", "2/", "-9223372036854775808/-1", "1.2.3", "0.0000000000000000001"}) {
        std::istringstream invalid(bad);
        invalid >> a;
        assert(invalid.fail() && a == F(-3, 4));
    }
}
