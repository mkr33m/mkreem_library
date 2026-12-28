#include "Math/crt.hpp"
#include "Math/floor_sum.hpp"
#include "Math/math.hpp"
#include "ac-library/atcoder/math.hpp"

#include <cassert>
#include <climits>
#include <cstdint>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

using Int = long long;
using Wide = __int128_t;
using Solution = std::pair<Int, Int>;

constexpr Int edge[] = {LLONG_MIN, LLONG_MIN + 1, -4294967296LL, -2, -1, 0, 1, 2,
                        INT_MAX, 4294967296LL, LLONG_MAX - 1, LLONG_MAX};
constexpr Int moduli[] = {1, 2, 3, 4, 6, 998244353, INT_MAX, 1LL << 31, UINT32_MAX,
                          1LL << 32, (1LL << 32) + 1, 3LL << 61, (1LL << 62) - 1,
                          1LL << 62, (1LL << 62) + 1, LLONG_MAX - 1, LLONG_MAX};

static_assert(math::pow_mod(-2, 3, 4294967297ULL) == 4294967289LL);
static_assert(math::pow_mod(-3, 3, 1LL << 62) == (1LL << 62) - 27);
static_assert(math::pow_mod(2, 64, 1 << 30) == 0);
static_assert(math::inv_mod(-3, 10) == 3 && !math::try_inv_mod(4, 6));
static_assert(math::crt(2, 6, 5, 9) == Solution{14, 18});
static_assert(math::linear_congruence(4, 6, 10) == Solution{4, 5});
static_assert(math::floor_sum(4, 5, -3, 2) == -4 && math::mod_sum(4, 5, -3, 2) == 10);
static_assert(math::floor_sum(32, 32, 31, 31) == 496);
static_assert(math::floor_sum(32, 33, 32, 31) == 496);

Int residue(Wide x, Int m) {
    return (x % m + m) % m;
}

void check_mod(Int a, Int b, Int n, Int m) {
    Int power = 1 % m;
    for (int i = 62; i >= 0; --i) {
        power = Wide(power) * power % m;
        if ((n >> i) & 1) power = residue(Wide(power) * a, m);
    }
    assert(math::pow_mod(a, n, m) == power);
    assert(math::pow_mod(a, n, static_cast<unsigned long long>(m)) == power);
    if (m <= UINT_MAX) assert(math::pow_mod(a, n, unsigned(m)) == power);
    if (m <= LONG_MAX) assert(math::pow_mod(a, n, long(m)) == power);
    if (m <= INT_MAX) {
        assert(math::pow_mod(a, n, int(m)) == power);
        assert(atcoder::pow_mod(a, n, int(m)) == power);
    }

    // gcd に LLONG_MIN を直接渡すと絶対値が表現できない。
    const Int g = std::gcd(residue(a, m), m);
    const auto inv = math::try_inv_mod(a, m);
    assert(inv.has_value() == (g == 1));
    if (inv) {
        assert(*inv == atcoder::inv_mod(a, m));
        assert(*inv == math::inv_mod(a, m));
        assert(residue(Wide(a) * *inv - 1, m) == 0);
    }
    const auto [x, period] = math::linear_congruence(a, b, m);
    if (b % g) {
        assert(x == 0 && period == 0);
    } else {
        assert(period == m / g && 0 <= x && x < period);
        assert((Wide(a) * x - b) % m == 0);
    }
}

void check_pair(Int r, Int m, Int s, Int n) {
    const auto sol = math::crt(r, m, s, n);
    assert(sol == math::crt({r, s}, {m, n}));
    assert(sol == math::crt(s, n, r, m));
    assert(sol == atcoder::crt({r, s}, {m, n}));
    const auto [x, period] = sol;
    if ((Wide(r) - s) % std::gcd(m, n)) {
        assert(x == 0 && period == 0);
    } else {
        assert(period == std::lcm(m, n) && 0 <= x && x < period);
        assert(x % m == residue(r, m) && x % n == residue(s, n));
    }
}

void check_small_crt(std::mt19937_64& rng) {
    const int count = rng() % 6;
    std::vector<Int> r(count), m(count);
    Int period = 1;
    for (int i = 0; i < count; ++i) {
        r[i] = Int(rng() % 101) - 50;
        m[i] = 1 + rng() % 12;
        period = std::lcm(period, m[i]);
    }
    Solution expected{0, 0};
    for (Int x = 0; x < period; ++x) {
        int i = 0;
        while (i < count && (x - r[i]) % m[i] == 0) ++i;
        if (i == count) {
            expected = {x, period};
            break;
        }
    }
    assert(math::crt(r, m) == expected);
}

void check_sums(Int n, Int m, Int a, Int b) {
    Wide floors = 0, remainders = 0;
    if (n <= 64) {
        for (Int i = 0; i < n; ++i) {
            const Wide v = Wide(a) * i + b;
            floors += v / m - (v % m < 0);
            remainders += residue(v, m);
        }
    } else {
        // 係数を正規化すれば ACL の答えは n(n-1)/2 以下で符号付き 64 bit に収まる。
        const Int u = residue(a, m), v = residue(b, m);
        const Wide pairs = Wide(n) * (n - 1) / 2;
        floors = atcoder::floor_sum(n, m, u, v);
        remainders = pairs * u + Wide(n) * v - floors * m;
        floors += pairs * ((Wide(a) - u) / m) + n * ((Wide(b) - v) / m);
    }
    assert(math::floor_sum_128(n, m, a, b) == floors);
    assert(math::mod_sum(n, m, a, b) == remainders);
    const auto low = math::floor_sum(n, m, a, b);
    assert(std::uint64_t(low) == std::uint64_t(floors));
    assert(low == atcoder::floor_sum(n, m, a, b));
}

int main() {
    for (Int a : edge) for (Int b : edge) {
        for (Int m : moduli) {
            for (Int n : {0LL, 1LL, 2LL, 63LL, 1LL << 62, LLONG_MAX}) check_mod(a, b, n, m);
            if (m <= UINT32_MAX) {
                for (Int n : {0LL, 1LL, 2LL, 63LL, 1LL << 31, 4294967295LL}) check_sums(n, m, a, b);
            }
        }
        check_pair(a, LLONG_MAX, b, LLONG_MAX);
        check_pair(a, LLONG_MAX - 1, b, 2);
        check_pair(a, 3000000000000000000LL, b, 4500000000000000000LL);
        check_pair(a, 3037000499LL, b, 3037000500LL);
        check_pair(a, 49, b, LLONG_MAX / 49);
    }
    // 互除法の反復回数が多い連続する Fibonacci 数。
    check_mod(4660046610375530309LL, LLONG_MIN, LLONG_MAX, 7540113804746346429LL);
    check_sums(UINT32_MAX, UINT32_MAX, 0, -1);

    // 反転時の n+1 の桁あふれ、初回からの折り返し、向きの切り替えが続く場合。
    for (Int b : {0LL, 1LL, 2147483647LL, 4294967294LL}) {
        check_sums(UINT32_MAX, UINT32_MAX, UINT32_MAX - 1, b);
        check_sums(UINT32_MAX, 2971215073LL, 1836311903LL, b);
        check_sums(UINT32_MAX, 2971215073LL, 1134903170LL, b);
    }

    // 表を使う法の全 (a,b,n mod m) と、表の直後の法を検査。
    for (int m = 1; m <= 33; ++m) for (int a = 0; a < m; ++a) {
        for (int b = 0; b < m; ++b) for (int d = 0; d < m; ++d) {
            check_sums(2 * m + d, m, a, b);
            check_sums(1LL * (UINT32_MAX / m - 1) * m + d, m, a, b);
        }
    }
    std::mt19937_64 rng(20261228);
    for (int i = 0; i < 12000; ++i) {
        const Int a = Int(rng()), b = Int(rng());
        constexpr Int limits[] = {INT_MAX, UINT32_MAX, LLONG_MAX};
        check_mod(a, b, rng() >> 1, 1 + rng() % limits[i % 3]);
        check_pair(a, 1 + rng() % INT_MAX, b, 1 + rng() % UINT32_MAX);
        check_small_crt(rng);
        const Int m = 1 + rng() % UINT32_MAX;
        check_sums(rng() % 65, m, a, b);
        check_sums(std::uint32_t(rng()), m, a, b);
    }
}
