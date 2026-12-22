#include "../Math/quotient_range.hpp"

#include <climits>
#include <cstdlib>
#include <iostream>
#include <random>
#include <type_traits>

namespace {
    using I = long long;
    using W = __int128_t;
    static_assert(std::is_same_v<decltype(sum_squared_quotients(1)), W>);

    void check(W actual, W expected, int line) {
        if (actual == expected) return;
        std::cerr << "line " << line << ": got " << actual << ", expected " << expected << '\n';
        std::abort();
    }
    #define CHECK_EQ(x, y) check((x), (y), __LINE__)

    // 逆元を持たない 2 が法の約数でも、整数として和を求めてから変換できる。
    struct Mint {
        I v;
        Mint(W x = 0) : v((x % 1000 + 1000) % 1000) {}
        Mint& operator+=(Mint b) { v = (v + b.v) % 1000; return *this; }
        friend Mint operator+(Mint a, Mint b) { return a += b; }
        friend Mint operator-(Mint a, Mint b) { return a.v - b.v; }
        friend Mint operator*(Mint a, Mint b) { return a.v * b.v; }
    };

    void check_range(I n, I l, I r) {
        W plain = 0, up = 0, rem = 0, weighted = 0, squared = 0;
        for (I i = l; i < r; ++i) {
            const W q = n / i;
            plain += q;
            up += q + (n % i != 0);
            rem += n % i;
            weighted += i * q;
            squared += q * q;
        }
        CHECK_EQ(sum_quotients(n, l, r), plain);
        CHECK_EQ(sum_ceil_quotients(n, l, r), up);
        CHECK_EQ(sum_remainders(n, l, r), rem);
        CHECK_EQ(sum_weighted_quotients(n, l, r), weighted);
        CHECK_EQ(sum_squared_quotients(n, l, r), squared);
        CHECK_EQ(sum_squared_quotients<Mint>(n, l, r).v, squared % 1000);
        auto width = [](I a, I b) { return b - a; };
        auto affine = [](I q) { return q - 1; };
        CHECK_EQ(quotient_sum(n, l, r, width, affine), plain - (r - l));
        if (l != 1 || n != r - 1) return;
        CHECK_EQ(sum_quotients(n), plain);
        CHECK_EQ(sum_ceil_quotients(n), up);
        CHECK_EQ(sum_remainders(n), rem);
        CHECK_EQ(sum_weighted_quotients(n), weighted);
        CHECK_EQ(sum_squared_quotients(n), squared);
        auto weight = [](I a, I b) { return (W(a) + b - 1) * (b - a) / 2; };
        CHECK_EQ(quotient_sum(n, weight, [](I q) { return q; }), weighted);
        CHECK_EQ(quotient_sum(n, width, [](I q) { return Mint(q); }).v, plain % 1000);
    }

    void check_large(I n) {
        W plain = 0, weighted = 0, squared = 0, up = n;
        for (I i = 1, j; i <= n; i = j + 1) {
            const W q = n / i;
            j = n / q;
            plain += q * (j - i + 1);
            weighted += q * ((W(i) + j) * (j - i + 1) / 2);
            squared += q * q * (j - i + 1);
        }
        for (I i = 1, j; i < n; i = j + 1) {
            const I q = (n - 1) / i;
            j = (n - 1) / q;
            up += W(q) * (j - i + 1);
        }
        CHECK_EQ(sum_quotients(n), plain);
        CHECK_EQ(sum_ceil_quotients(n), up);
        CHECK_EQ(sum_squared_quotients(n), squared);
        CHECK_EQ(sum_weighted_quotients(n), weighted);
        CHECK_EQ(sum_remainders(n), W(n) * n - weighted);
        CHECK_EQ(sum_remainders<Mint>(n).v, (W(n) * n - weighted) % 1000);
        CHECK_EQ(count_product_leq(n, n, n), plain);
    }

    void check_products() {
        for (I a = 0; a <= 80; ++a) for (I b = 0; b <= 80; ++b) {
            I equal = 0;
            for (I i = 1; i <= std::max(a, b); ++i) equal += (a / i == b / i);
            CHECK_EQ(count_equal_quotients(a, b), equal);
        }
        for (I a = 0; a <= 20; ++a) for (I b = 0; b <= 20; ++b) {
            for (I x = -1; x <= a * b + 1; ++x) {
                I leq = 0, interval = 0;
                for (I i = 1; i <= a; ++i) for (I j = 1; j <= b; ++j) {
                    leq += (i * j <= x);
                    interval += (x / 2 <= i * j && i * j < x);
                }
                CHECK_EQ(count_product_leq(a, b, x), leq);
                if (x >= 0) CHECK_EQ(count_product_range(a, b, x / 2, x), interval);
            }
        }
        CHECK_EQ(count_product_leq(2, LLONG_MAX, LLONG_MAX), W(LLONG_MAX) + LLONG_MAX / 2);
        CHECK_EQ(count_product_range(3, 4, LLONG_MIN, LLONG_MAX), 12);
        CHECK_EQ(count_product_range(3, 4, LLONG_MIN, LLONG_MIN), 0);
        CHECK_EQ(count_equal_quotients(LLONG_MAX, LLONG_MAX), LLONG_MAX);
        CHECK_EQ(count_equal_quotients(LLONG_MAX, LLONG_MAX / 2 + 1), 1);
    }

    void check_hyperbola() {
        auto f = [](I i) { return i; };
        auto g = [](I i) { return 2 * i - 2; };
        auto pf = [](I x) { return x * (x + 1) / 2; };
        auto pg = [](I x) { return x * (x - 1); };
        for (I n = 0; n <= 500; ++n) {
            W expected = 0;
            for (I i = 1; i <= n; ++i)
                for (I j = 1; i * j <= n; ++j) expected += f(i) * g(j);
            CHECK_EQ(hyperbola_sum(n, f, g, pf, pg), expected);
            auto mf = [&](I i) { return Mint(f(i)); };
            auto mpf = [&](I x) { return Mint(pf(x)); };
            CHECK_EQ(hyperbola_sum(n, mf, g, mpf, pg).v, expected % 1000);
        }
        auto big = [](I) { return 1000000000LL; };
        auto prefix = [](I x) { return 1000000000LL * x; };
        CHECK_EQ(hyperbola_sum(10, big, big, prefix, prefix), W(27) * 1000000000000000000LL);
    }
} // namespace

int main() {
    for (I n = 0; n <= 1000; ++n) check_range(n, 1, n + 1);
    for (I n = 0; n <= 40; ++n)
        for (I l = 1; l <= n + 4; ++l)
            for (I r = l; r <= n + 4; ++r) check_range(n, l, r);
    std::mt19937_64 rng(133799);
    for (int test = 0; test < 5000; ++test) {
        const I n = rng() % 1000000000000LL, l = 1 + rng() % 2000000;
        check_range(n, l, l + rng() % 400);
    }
    check_range(LLONG_MAX, 1, 1000);
    check_range(LLONG_MAX, LLONG_MAX - 100, LLONG_MAX);
    check_range(0, LLONG_MAX, LLONG_MAX);
    check_large(UINT32_MAX);
    check_large(1LL << 32);
    check_large(10000000000LL);
    // 整数の直前・直後、倍精度による除算と整数除算の切り替え境界。
    for (I i = 1; i < 100000; i += 7) {
        const I bound = 1LL << 52, base = (bound / i) * i;
        for (I n : {base - 1, base, base + 1, bound, bound + 1}) {
            auto term = [](W, W q) { return q; };
            CHECK_EQ(quotient_sum_detail::small(n, i, i + 1, term), n / i);
        }
    }
    check_products();
    check_hyperbola();
}
