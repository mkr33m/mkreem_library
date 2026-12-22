#include <algorithm>
#include <array>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <random>
#include <type_traits>
#include <vector>
#include "../Math/math.hpp"

using U64 = std::uint64_t;
using U128 = __uint128_t;
using I128 = __int128_t;

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); std::abort(); \
} } while (false)

static_assert(math::floor(-7LL, 3) == -3 && math::ceil(-7, 3LL) == -2);
static_assert(math::mod(-7, 3) == 2 && math::round_div(-3, 2) == -2);
static_assert(math::mul_cap(UINT64_MAX, 2, 13) == 13);
static_assert(math::bit_width(UINT64_MAX) == 64 && math::digit_count(UINT64_MAX) == 20);

static_assert(std::is_same_v<decltype(math::floor<ll>(7LL, 3ULL)), ll>);
static_assert(std::is_same_v<decltype(math::ceil<int>(-1, 2U)), int>);
static_assert(std::min(1, math::ceil<int>(-1, 2U)) == 0);
static_assert(math::floor(-7LL, 3U) == -3 && math::ceil(-7, 3U) == -2);
static_assert(math::mod(-1LL, UINT64_MAX) == __int128_t(UINT64_MAX) - 1);
static_assert(math::ceil(UINT64_MAX, 2) == (U64(1) << 63));
static_assert(math::gcd_all({}) == 0 && math::lcm_all({}) == 1);
static_assert(math::lcm_all({UINT64_MAX, UINT64_MAX - 1, U64(0)}) == 0);
static_assert(math::square_sum(3024616) == 9223371388520336796LL);
static_assert(math::is_palindrome(0) && math::from_digits({}) == 0);

void check_division(long long x, long long m) {
    auto [q, r] = math::divmod(x, m);
    CHECK(0 <= I128(r) && I128(r) < m && I128(q) * m + r == x);
    CHECK(math::mod(x, m) == r && math::floor(x, m) == q);
    CHECK(math::ceil(x, m) == q + (r != 0));
    const I128 lo = I128(q) * m, hi = lo + (r ? m : 0);
    if (lo >= LLONG_MIN) CHECK(math::floor_multiple(x, m) == lo);
    if (hi <= LLONG_MAX) CHECK(math::ceil_multiple(x, m) == hi);
    const I128 mag = x < 0 ? -I128(x) : I128(x);
    CHECK(math::round_div(x, m) == ((mag + m / 2) / m) * (x < 0 ? -1 : 1));
}

void check_products(U64 a, U64 b, U64 cap) {
    auto clamp = [cap](U128 n) { return n > cap ? cap : U64(n); };
    const U128 p = U128(a) * b;
    CHECK(math::add_cap(a, b, cap) == clamp(U128(a) + b));
    CHECK(math::mul_cap(a, b, cap) == clamp(p));
    CHECK(math::lcm_cap(a, b, cap) == (p ? clamp(p / std::gcd(a, b)) : 0));
    if (!cap) return;
    const U128 q = p / cap, r = p % cap;
    if (q <= UINT64_MAX) CHECK(math::mul_div_floor(a, b, cap) == q);
    if (q + (r != 0) <= UINT64_MAX) CHECK(math::mul_div_ceil(a, b, cap) == q + (r != 0));
}

void check_sums() {
    for (int l = -20; l <= 20; ++l) for (int r = l; r <= 20; ++r) {
        int sum = 0;
        for (int x = l; x < r; ++x) sum += x;
        CHECK(math::range_sum(l, r) == sum);
        for (int m = 1; m <= 9; ++m) for (int a = -12; a <= 12; ++a) {
            U64 count = 0;
            for (int x = l; x < r; ++x) count += (x - a) % m == 0;
            CHECK(math::count_congruent(l, r, m, a) == count);
            if (!a) {
                CHECK(math::count_congruent(l, r, m) == count);
                CHECK(math::count_multiples(l, r, m) == count);
            }
        }
    }
    long long sum = 0, sq = 0, ap = 0;
    for (int n = 0; n <= 1000; ++n) {
        sum += n;
        sq += n * n;
        CHECK(math::triangular(n) == sum && math::square_sum(n) == sq);
        CHECK(math::arith_sum(7, -3, n) == ap);
        ap += 7 - 3 * n;
    }
    CHECK(math::triangular(4294967295LL) == 9223372034707292160LL);
    CHECK(math::square_sum(3000000) == 9000004500000500000LL);
    CHECK(math::arith_sum(LLONG_MIN, LLONG_MAX, 3) == -3);
    CHECK(math::range_sum(LLONG_MIN, LLONG_MIN + 1) == LLONG_MIN);
    CHECK(math::range_sum(-LLONG_MAX, LLONG_MAX) == -LLONG_MAX);
    CHECK(math::count_multiples(LLONG_MIN, LLONG_MAX, 1) == UINT64_MAX);
    CHECK(math::count_congruent(LLONG_MIN, LLONG_MAX, 2, LLONG_MAX) == U64(LLONG_MAX));
    CHECK(math::count_congruent(LLONG_MIN, LLONG_MAX, LLONG_MAX, LLONG_MIN) == 3);
}

void check_bits(U64 n) {
    int width = 0, first = -1;
    for (U64 x = n; x; x >>= 1, ++width)
        if ((x & 1) && first < 0) first = width;
    const U64 hi = width ? U64(1) << (width - 1) : 0;
    CHECK(math::bit_width(n) == width && math::msb(n) == width - 1);
    CHECK(math::lsb(n) == first && math::lowbit(n) == (n ? U64(1) << first : 0));
    CHECK(math::is_pow2(n) == (n && n == hi));
    CHECK(math::pow2_floor(n) == hi);
    CHECK(math::pow2_ceil(n) == (!n ? 1 : n == hi ? hi : hi * 2));
}

void check_digits(U64 n, int base) {
    std::vector<int> v;
    U64 x = n, sum = 0;
    U128 rev = 0;
    do {
        v.push_back(int(x % base));
        sum += v.back();
        rev = rev * base + v.back();
        x /= base;
    } while (x);
    std::reverse(v.begin(), v.end());
    CHECK(math::digit_count(n, base) == int(v.size()) && math::digit_sum(n, base) == sum);
    CHECK(math::digits(n, base) == v && math::from_digits(v, base) == n);
    CHECK(math::is_palindrome(n, base) == (n == rev));
    if (rev <= UINT64_MAX) CHECK(math::reverse_digits(n, base) == rev);
}

void check_misc() {
    CHECK(math::sgn(LLONG_MIN) == -1 && !math::sgn(0) && math::sgn(UINT64_MAX) == 1);
    CHECK(math::abs_diff(LLONG_MIN, LLONG_MAX) == UINT64_MAX);
    CHECK(math::abs_diff(LLONG_MAX, LLONG_MIN) == UINT64_MAX);
    CHECK(math::gcd_all({-12, 18}) == 6 && math::lcm_all({-12, 18}) == 36);
    CHECK(math::gcd_all(std::vector<int>{}) == 0 && math::lcm_all(std::vector<int>{}) == 1);
    CHECK(math::lcm_all({0, 0}) == 0 && math::gcd_all({LLONG_MIN, 0LL}) == (U64(1) << 63));
    CHECK(math::is_cube(LLONG_MIN) && !math::is_cube(LLONG_MAX));
    CHECK(math::is_kth_power(LLONG_MIN, 63) && !math::is_kth_power(-64, 2));
    CHECK(math::is_kth_power(-1, INT_MAX) && !math::is_kth_power(UINT64_MAX, INT_MAX));
    for (int k = 1; k <= 10; ++k) {
        std::array<bool, 257> power{};
        for (int x = -128; x <= 128; ++x) {
            I128 p = 1;
            for (int j = 0; j < k; ++j) p *= x;
            if (-128 <= p && p <= 128) power[int(p) + 128] = true;
        }
        for (int n = -128; n <= 128; ++n) CHECK(math::is_kth_power(n, k) == power[n + 128]);
    }
    CHECK(math::is_kth_power((U64(1) << 63), 63));
    CHECK(math::is_cube(2642245ULL * 2642245 * 2642245));
    CHECK(math::is_kth_power(4294967295ULL * 4294967295, 2));
    // x^k の前後を調べ、特に表の比較が飽和する境界を確かめる。
    for (U64 x = 2; x <= 256; ++x) {
        U128 p = x;
        for (int k = 2; k < 64; ++k) {
            p *= x;
            if (p > UINT64_MAX) break;
            CHECK(math::is_kth_power(U64(p), k));
            CHECK(!math::is_kth_power(U64(p - 1), k));
            if (p < UINT64_MAX) CHECK(!math::is_kth_power(U64(p + 1), k));
        }
    }
    CHECK(math::xor_prefix(UINT64_MAX) == 0);
    CHECK(math::xor_range(UINT64_MAX - 1, UINT64_MAX) == UINT64_MAX - 1);
    for (U64 l = 0; l < 100; ++l) {
        U64 x = 0;
        for (U64 r = l; r <= 100; ++r) {
            CHECK(math::xor_range(l, r) == x);
            x ^= r;
            if (!l) CHECK(math::xor_prefix(r) == x);
        }
    }
}

int main() {
    for (auto x : {LLONG_MIN, -5LL, -1LL, 0LL, 1LL, 5LL, LLONG_MAX})
        for (auto m : {1LL, 2LL, 3LL, LLONG_MAX}) check_division(x, m);
    const U64 edges[] = {0, 1, 2, 3, LLONG_MAX, U64(1) << 63, UINT64_MAX};
    for (U64 a : edges) for (U64 cap : edges) {
        for (U64 b : edges) check_products(a, b, cap);
        U64 p = 1;
        for (int e = 0; e <= 65; ++e) {
            CHECK(math::pow_cap(a, e, cap) == std::min(p, cap));
            p = U64(std::min<U128>(U128(p) * a, cap));
        }
    }
    CHECK(math::pow_cap(1, UINT64_MAX, 10) == 1);
    CHECK(math::pow_cap(2, UINT64_MAX, UINT64_MAX) == UINT64_MAX);
    check_sums();
    check_misc();
    CHECK(math::from_digits({0, 1, 0}) == 10 && math::from_digits(std::vector<int>{}) == 0);
    CHECK(math::digits(0) == std::vector<int>{0} && math::is_palindrome(1001));
    for (int b : {2, 3, 4, 8, 10, 16, 36, 256, 1000, INT_MAX}) {
        check_digits(0, b);
        check_digits(UINT64_MAX, b);
        for (U128 p = 1; p <= UINT64_MAX; p *= b)
            for (U64 n : {U64(p - 1), U64(p), U64(p + 1)}) {
                check_digits(n, b);
                if (b == 2) check_bits(n);
            }
    }
    std::mt19937_64 rng(20261222);
    for (int i = 0; i < 10000; ++i) {
        const U64 n = rng();
        check_division(static_cast<long long>(n), 1 + rng() % LLONG_MAX);
        check_products(n, rng(), rng());
        long long l = static_cast<long long>(rng()), r = static_cast<long long>(rng());
        if (l > r) std::swap(l, r);
        const long long a = static_cast<long long>(n), m = 1 + rng() % LLONG_MAX;
        auto up = [m](I128 x) { return x / m + (x % m > 0); };
        CHECK(math::count_congruent(l, r, m, a) == up(I128(r) - a) - up(I128(l) - a));
        CHECK(math::count_multiples(l, r, m) == up(r) - up(l));
        const U64 b = rng() % 70, e = rng() % 70, lim = rng();
        U128 p = 1;
        for (U64 j = 0; j < e; ++j) p = std::min<U128>(p * b, lim);
        CHECK(math::pow_cap(b, e, lim) == std::min<U128>(p, lim));
        check_bits(n);
        check_digits(n, 10);
        check_digits(n, 2 + rng() % 35);
    }
}
