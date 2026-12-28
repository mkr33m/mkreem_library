#include "Math/ModInt.hpp"
#include "Math/detail/modint_traits.hpp"
#include <atcoder/modint>
#include <cassert>
#include <climits>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

static_assert(modular::detail::fixed<atcoder::modint998244353>);
static_assert(modular::detail::dynamic<atcoder::modint>);

using S = StaticModInt<12>;
using D = DynamicModInt<>;
using U64 = unsigned long long;
using I128 = __int128;
using U128 = unsigned __int128;

static_assert(std::is_same_v<D, ModInt> && std::is_same_v<D, DynamicModInt<-1>>);
static_assert(std::is_same_v<S::mint, S> && std::is_same_v<D::mint, D>);
static_assert(std::is_same_v<modular::static_modint<12>, S>);
static_assert(std::is_same_v<modular::dynamic_modint<7>, DynamicModInt<7>>);
static_assert(std::is_same_v<modular::modint, D>);
static_assert(std::is_same_v<modular::modint998244353, StaticModInt<998244353>>);
static_assert(std::is_same_v<modular::modint1000000007, StaticModInt<1000000007>>);
static_assert(std::is_same_v<ModInt998244353, modular::modint998244353>);
static_assert(std::is_same_v<ModInt1000000007, modular::modint1000000007>);
static_assert(std::is_same_v<decltype(S().try_inv()), std::optional<S>>);
static_assert(sizeof(S) == 4 && sizeof(D) == 4);
static_assert(std::is_trivially_copyable_v<S> && std::is_trivially_copyable_v<D>);
static_assert(!std::is_convertible_v<S, D> && !std::is_convertible_v<S, StaticModInt<7>>);
static_assert(std::is_same_v<decltype(S().val()), unsigned int>);
static_assert(S::mod() == 12 && S::raw(11).val() == 11 && S().val() == 0);
static_assert(2 * S(-1) + 5 == 3 && S(5).pow(0) == 1 && S(5).pow(11) == 5);
static_assert(S(5).pow(-1) == 5 && S(7) / 5 == 11);
static_assert(StaticModInt<1>(0).pow(0).val() == 0);

template<class M>
void check_constructors() {
    const int m = M::mod();
    auto check = [](auto v) {
        const int m = M::mod();
        if constexpr (std::numeric_limits<decltype(v)>::is_signed) {
            const I128 r = I128(v) % m;
            assert(M(v).val() == unsigned(r < 0 ? r + m : r));
        } else {
            assert(M(v).val() == U128(v) % m);
        }
    };
    check(false);
    check(true);
    for (int i = SCHAR_MIN; i <= SCHAR_MAX; ++i) check(static_cast<signed char>(i));
    for (int i = 0; i <= UCHAR_MAX; ++i) check(static_cast<unsigned char>(i));
    check(static_cast<unsigned short>(65001));
    check(-m);
    check(m);
    check(INT_MIN);
    check(INT_MAX);
    check(UINT_MAX);
    check(LLONG_MIN);
    check(LLONG_MAX);
    check(ULLONG_MAX);
    const U64 multiple = ULLONG_MAX / m * m;
    check(multiple - 1);
    check(multiple);
    check(std::numeric_limits<I128>::min());
    check(std::numeric_limits<I128>::max());
    check(std::numeric_limits<U128>::max());
    assert(M(-1).pow(LLONG_MAX) == -1);
    assert(M(-1).pow(static_cast<signed char>(-127)) == -1);
    M x;
    std::istringstream in("  -0007 +13 -9223372036854775808");
    assert(in >> x && x == -7);
    assert(in >> x && x == 13);
    assert(in >> x && x == LLONG_MIN);
    std::ostringstream out;
    out << x;
    assert(out.str() == std::to_string(x.val()));

    for (int len : {8, 9, 10, 17, 18, 19, 4097}) {
        std::string digits(len, '9');
        digits[len / 2] = '0';
        unsigned r = 0;
        for (char c : digits) r = (U64(r) * 10 + (c - '0')) % m;
        std::istringstream big("+" + digits + " -" + digits);
        assert(big >> x && x.val() == r);
        assert(big >> x && x.val() == (m - r) % m);
    }
    for (const char* s : {"", "+", "-", "++1", "1.2", "-123x", "9876543210!", "123/"}) {
        std::istringstream bad(s);
        x = -1;
        bad >> x;
        assert(bad.fail() && x == -1);
    }
}

template<class M>
void check_powers_and_batch() {
    const unsigned m = M::mod();
    std::vector<M> a;
    assert(batch_inv(a).empty());
    for (int i = 2; i <= 127; ++i) {
        if (std::gcd(i, m) == 1) a.emplace_back(i);
    }
    const M x = a.front();
    for (std::size_t n = 1; n <= 12 && n <= a.size(); ++n) {
        const std::vector<M> prefix(a.begin(), a.begin() + n);
        const auto inv = batch_inv(prefix);
        assert(inv.size() == prefix.size());
        for (std::size_t i = 0; i < n; ++i) assert(inv[i] == prefix[i].inv());
    }
    const auto original = a;
    const auto b = batch_inv(a);
    assert(a == original && a.size() == b.size());
    for (std::size_t i = 0; i < a.size(); ++i) assert(a[i] * b[i] == 1);

    // 最小負数を符号付きのまま反転できない場合も、絶対値の各ビットから検算する。
    U64 p = x.val(), all = 1 % m;
    for (int i = 0; i < 128; ++i) {
        all = (all * p) % m;
        if (i == 63) {
            assert(x.pow(LLONG_MIN) * p == 1);
            assert(x.pow(ULLONG_MAX).val() == all);
        }
        if (i == 127) {
            assert(x.pow(std::numeric_limits<I128>::min()) * p == 1);
            assert(x.pow(std::numeric_limits<U128>::max()).val() == all);
        }
        p = (p * p) % m;
    }
}

template<class M>
void check_large_batch() {
    const unsigned m = M::mod();
    std::mt19937 rng(m);
    std::vector<M> a{1, -1};
    a.reserve(65001);
    for (std::size_t n : {31, 32, 33, 63, 64, 65, 71, 72, 79, 80, 87, 88, 95, 96, 127, 128, 129, 511, 512, 513, 543, 1000, 2048,
                          4095, 4096, 4097, 30000, 65001}) {
        while (a.size() < n) {
            const unsigned v = rng() % m;
            if (std::gcd(v, m) == 1) a.push_back(M::raw(v));
        }
        const auto b = batch_inv(a);
        assert(b.size() == n);
        for (std::size_t i = 0; i < n; ++i) {
            assert(b[i].val() < m);
            assert(U64(a[i].val()) * b[i].val() % m == 1 % m);
        }
    }
}

template<class M, class A>
void check_pair(unsigned a, unsigned b) {
    const unsigned m = M::mod();
    const M x = M::raw(a), y = M::raw(b);
    assert(x.val() == a && y.val() == b);
    assert((x == y) == (a == b) && (x != y) == (a != b));
    assert(+x == x && (-x).val() == (m - a) % m);
    assert((x + y).val() == (a + b) % m);
    assert((x - y).val() == (a + m - b) % m);
    assert((x * y).val() == (U64(a) * b) % m);
    M t = x;
    assert((t += y) == x + y && (t -= y) == x);
    assert((t *= y) == x * y);
    assert(a + y == x + b && a - y == x - b && a * y == x * b);
    M z = x;
    assert(z++ == x && z.val() == (a + 1) % m);
    assert(--z == x);
    assert(z-- == x && z.val() == (a + m - 1) % m);
    assert(++z == x);
    assert((z += z) == x + x);
    assert((z -= z) == 0);
    z = x;
    assert((z *= z) == x * x);
    const A ax = a, ay = b;
    assert((x * y).val() == unsigned((ax * ay).val()));
    assert(x.pow(b).val() == unsigned(ax.pow(b).val()));
    const auto inv = y.try_inv();
    assert(inv.has_value() == (std::gcd(b, m) == 1));
    if (inv) {
        assert(*inv == y.inv() && y.pow(-3) == inv->pow(3));
        assert((U64(y.inv().val()) * b) % m == 1 % m);
        assert((x / y).val() == unsigned((ax / ay).val()));
        assert((t /= y) == x);
        assert(a / y == x / b);
        z = y;
        assert((z /= z) == 1);
    }
}

// 最大の法での繰り上がり・繰り下がりと、互除法が長く続く連続 Fibonacci 数。
template<class M, class A>
void check_edges() {
    const unsigned m = M::mod();
    const unsigned v[] = {0, 1 % m, m / 2, (m / 2 + 1) % m, m - 1, 1134903170u % m};
    for (unsigned a : v) for (unsigned b : v) check_pair<M, A>(a, b);
}

template<int m>
void check_static(std::mt19937_64& rng) {
    using M = StaticModInt<m>;
    using A = atcoder::static_modint<m>;
    check_constructors<M>();
    check_powers_and_batch<M>();
    check_large_batch<M>();
    check_edges<M, A>();
    for (int i = 0; i < 1000; ++i) {
        const U64 a = rng(), b = rng();
        assert(M(a).val() == a % m);
        check_pair<M, A>(a % m, b % m);
    }
}

// 0 番の番兵と、通常の一括逆元との一致を独立した整数の積でも検算。
template<class M>
void check_table(int n) {
    const auto t = inverse_table<M>(n);
    assert(t.size() == std::size_t(n + 1) && t[0].val() == 0);
    if (!n) return;
    std::vector<M> a(n);
    std::iota(a.begin(), a.end(), M::raw(1));
    const auto b = batch_inv(a);
    for (int i = 1; i <= n; ++i) {
        assert(t[i] == b[i - 1] && t[i].val() < unsigned(M::mod()));
        assert(U64(i) * t[i].val() % M::mod() == 1);
    }
}

int main() {
    std::mt19937_64 rng(1628731);
    check_static<1>(rng);
    check_static<2>(rng);
    check_static<12>(rng);
    check_static<998244353>(rng);
    check_static<1000000007>(rng);
    check_static<INT_MAX>(rng);
    for (int n = 511; n <= 544; ++n) check_table<ModInt998244353>(n);
    for (int n : {0, 1, 31, 32, 33, 127, 128, 129, 4095, 4096, 4097, 65536}) {
        check_table<ModInt998244353>(n);
        check_table<StaticModInt<INT_MAX>>(n);
    }
    check_large_batch<StaticModInt<(1 << 30) - 1>>();
    check_large_batch<StaticModInt<(1 << 30) + 1>>();

    using A = atcoder::modint;
    assert(D::mod() == 998244353);
    DynamicModInt<42>::set_mod(17);
    const DynamicModInt<42> keep = -1;
    D::set_mod(1009 * 1013);
    check_table<D>(1008); // 合成数でも、この範囲には非可逆元がない。
    D::set_mod(65537);
    check_table<D>(65536);
    for (int m = 1; m <= 129; ++m) {
        D::set_mod(m);
        for (int x = 0; x < m; ++x) {
            auto v = D::raw(x).try_inv();
            assert(bool(v) == (std::gcd(x, m) == 1));
            if (v) assert(U64(v->val()) * x % m == 1u % m);
        }
    }
    for (int m = 1; m <= 32; ++m) {
        D::set_mod(m);
        A::set_mod(m);
        for (int a = 0; a < m; ++a) {
            unsigned power = 1 % m;
            for (int b = 0; b < m; ++b) {
                check_pair<D, A>(a, b);
                assert(D(a).pow(b).val() == power);
                power = power * a % m;
            }
        }
    }
    for (int m : {1, 2, 256, 998244353, 1000000007, (1 << 30) - 1, 1 << 30, (1 << 30) + 1,
                  1836311903, 2000000000, INT_MAX - 1, INT_MAX, 999999999, 998244353}) {
        D::set_mod(m);
        A::set_mod(m);
        check_constructors<D>();
        check_powers_and_batch<D>();
        check_large_batch<D>();
        check_edges<D, A>();
        if (m <= 2) check_table<D>(m - 1);
        if (m == 998244353 || m == INT_MAX) check_table<D>(65537);
    }
    for (int i = 0; i < 20000; ++i) {
        const int m = 1 + int(rng() % INT_MAX);
        D::set_mod(m);
        A::set_mod(m);
        const U64 a = rng(), b = rng();
        assert(D::mod() == m && D(a).val() == a % m);
        const long long x = static_cast<long long>(rng() >> 1);
        for (long long y : {x, -x, LLONG_MIN, LLONG_MAX})
            assert(D(y).val() == unsigned((y % m + m) % m));
        const U128 wide = (U128(a) << 64) | b;
        assert(D(wide).val() == wide % m);
        const I128 negative = -I128(wide >> 1);
        assert(D(negative).val() == unsigned(A(negative).val()));
        assert(D(a).pow(b).val() == unsigned((A(a).pow(b >> 1).pow(2) * (b & 1 ? A(a) : A(1))).val()));
        check_pair<D, A>(a % m, b % m);
    }
    assert(keep.mod() == 17 && (keep * keep).val() == 1);
}
