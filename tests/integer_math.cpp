#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>
#include "../Math/math.hpp"
#include "../Math/kth_root_integer.hpp"
#include "../Math/is_prime.hpp"

using U64 = std::uint64_t;
using U128 = __uint128_t;
using I128 = __int128_t;

static_assert(math::floor(-7, 3) == -3 && math::ceil(-7, 3) == -2);
static_assert(math::pow(-2, 63) == LLONG_MIN);
static_assert(math::log2_floor(UINT64_MAX) == 63 && math::log2_ceil(UINT64_MAX) == 64);

// NDEBUG でも検証を省略しない。
#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); std::abort(); \
} } while (false)

void check_sieve(int n) {
    const IsPrime sieve(n);
    CHECK(sieve.limit() == n);
    for (int x : {INT_MIN, -1, n + 1, INT_MAX}) CHECK(!sieve.is_prime(x));
    std::vector<char> composite(n + 1);
    std::vector<int> primes;
    for (int x = 0; x <= n; ++x) {
        const bool prime = x >= 2 && !composite[x];
        CHECK(sieve.is_prime(x) == prime);
        if (!prime) continue;
        primes.push_back(x);
        for (int y = x + x; y <= n; y += x) composite[y] = true;
    }
    CHECK(sieve.get_primes() == primes);
    CHECK(std::size_t(sieve.count()) == primes.size());
}

// x^k と n の大小を直接比較。乗算直前の積は必ず 64 bit に収まる。
int compare_power(U64 x, int k, U64 n) {
    U128 p = 1;
    if (x < 2) return (x > n) - (x < n);
    while (k--) {
        p *= x;
        if (p > n) return 1;
    }
    return p == n ? 0 : -1;
}

void check_root(U64 n, int k) {
    const U64 r = kth_root_integer(n, k);
    const int cmp = compare_power(r, k, n);
    CHECK(cmp <= 0);
    CHECK(r == UINT64_MAX || compare_power(r + 1, k, n) > 0);
    CHECK(kth_root_integer_ceil(n, k) == r + (cmp < 0));
    CHECK(math::kth_root_integer(n, k) == r);
    CHECK(math::kth_root_integer_ceil(n, k) == r + (cmp < 0));
}

template<class T>
void check_sqrt(T n) {
    const U128 r = math::sqrt_floor(n);
    CHECK(r <= UINT64_MAX);
    // (r + 1)^2 が 2^128 になる場合も剰余で判定できる。
    CHECK(r * r <= U128(n) && U128(n) - r * r <= 2 * r);
    CHECK(U128(math::sqrt_ceil(n)) == r + (r * r != U128(n)));
    CHECK(math::is_square(n) == (r * r == U128(n)));
}

void check_log(U64 n) {
    int e = -1;
    for (U64 x = n; x; x >>= 1) ++e;
    CHECK(math::log2_floor(n) == e);
    CHECK(math::log2_ceil(n) == e + ((n & (n - 1)) != 0));
}

void check_division(long long x, long long m) {
    const I128 lo = math::floor(x, m), hi = math::ceil(x, m);
    CHECK(lo * m <= x && x < (lo + 1) * m);
    CHECK((hi - 1) * m < x && x <= hi * m);
}

int main() {
    for (int n = 0; n <= 260; ++n) check_sieve(n);
    for (int n : {65535, 65536, 65537, 983039, 983040, 983041, 2000003}) check_sieve(n);

    for (long long x : {LLONG_MIN, -7LL, -1LL, 0LL, 1LL, 7LL, LLONG_MAX})
        for (long long m : {1LL, 2LL, 3LL, LLONG_MAX}) check_division(x, m);
    CHECK(math::floor(UINT64_MAX, U64(2)) == UINT64_MAX / 2);
    CHECK(math::ceil(UINT64_MAX, U64(2)) == U64(1) << 63);
    CHECK(math::pow(0, 0) == 1 && math::pow(-1, LLONG_MAX) == -1);
    CHECK(math::pow(0, 64) == 0 && math::pow(-1, 64) == 1 && math::pow(1, LLONG_MAX) == 1);
    CHECK(math::pow(-2, 63) == LLONG_MIN && math::pow(LLONG_MIN, 1) == LLONG_MIN);
    for (int x = -9; x <= 9; ++x) {
        long long p = 1;
        for (int e = 1; e <= 19; ++e) {
            p *= x;
            CHECK(math::pow(x, e) == p);
        }
    }

    CHECK(!math::is_square(-1) && !math::is_square(LLONG_MIN));
    check_sqrt(INT_MAX);
    check_sqrt(LLONG_MAX);
    check_sqrt(UINT64_MAX);
    check_sqrt(U128(1) << 64);
    check_sqrt(U128(UINT64_MAX) * UINT64_MAX - 1);
    check_sqrt(U128(UINT64_MAX) * UINT64_MAX);
    check_sqrt(~U128(0));
    check_sqrt(I128(~U128(0) >> 1));
    CHECK(math::log2_floor(0) == -1 && math::log2_ceil(0) == -1);
    CHECK(math::log2_floor(LLONG_MAX) == 62 && math::log2_ceil(LLONG_MAX) == 63);
    check_log(UINT64_MAX);
    for (int i = 0; i < 64; ++i) {
        const U64 p = U64(1) << i;
        for (U64 x : {p - 1, p, p + 1}) check_log(x);
    }

    for (int k = 1; k <= 65; ++k) {
        for (int n = 0; n <= 256; ++n) check_root(n, k);
        check_root(UINT64_MAX, k);
    }
    for (U64 n : {U64(0), U64(1), U64(2), UINT64_MAX}) check_root(n, INT_MAX);
    auto check_powers = [](U64 x) {
        U128 p = x;
        for (int k = 2; k <= 63; ++k) {
            p *= x;
            if (p > UINT64_MAX) break;
            for (U64 n : {U64(p) - 1, U64(p), U64(p) + 1}) {
                check_root(n, k);
                if (k == 2) check_sqrt(n);
            }
        }
    };
    for (int x = 2; x <= 4096; ++x) check_powers(x);
    for (U64 x : {65535U, 2642245U, 4294967295U}) check_powers(x);

    std::mt19937_64 rng(20261222);
    for (int i = 0; i < 50000; ++i) {
        const U64 n = rng();
        check_root(n, 1 + i % 64);
        check_sqrt(n);
        check_log(n);
        check_division(static_cast<long long>(n), 1 + rng() % LLONG_MAX);
        const U128 square = U128(n) * n;
        check_sqrt(square);
        if (square) check_sqrt(square - 1);
        check_sqrt(square + 1);
        check_sqrt((U128(n) << 64) | rng());
        check_powers(n & UINT32_MAX);
    }
}
