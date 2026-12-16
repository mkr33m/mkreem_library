#ifndef mkreem_detail_factorization_HPP
#define mkreem_detail_factorization_HPP

#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

namespace factorization_detail {
using U64 = std::uint64_t;

// 奇数 a の 2^64 を法とする逆元。初期値は mod 8 で正しく、毎回精度が倍になる。
constexpr U64 inverse_odd(U64 a) {
    U64 x = a;
    for (int i = 0; i < 5; ++i) x *= 2 - a * x;
    return x;
}

inline U64 high_product(U64 a, U64 b) {
#if defined(__SIZEOF_INT128__) && !defined(MKREEM_FACTORIZATION_PORTABLE)
    return static_cast<U64>((__uint128_t(a) * b) >> 64);
#else
    const U64 al = std::uint32_t(a), ah = a >> 32, bl = std::uint32_t(b), bh = b >> 32;
    const U64 mid = ah * bl + ((al * bl) >> 32);
    return ah * bh + (mid >> 32) + ((al * bh + std::uint32_t(mid)) >> 32);
#endif
}

// R = 2^64。奇数 n > 1 に対し、剰余を xR mod n で保持する。
struct Montgomery {
    U64 n, inv, one, r2;

    explicit Montgomery(U64 n) : n(n), inv(inverse_odd(n)), one(-n % n) {
#if defined(__SIZEOF_INT128__) && !defined(MKREEM_FACTORIZATION_PORTABLE)
        r2 = static_cast<U64>(__uint128_t(one) * one % n);
#else
        r2 = one;
        for (int i = 0; i < 64; ++i) r2 = add(r2, r2);
#endif
    }

    U64 add(U64 a, U64 b) const {
        return a >= n - b ? a - (n - b) : a + b;
    }

    // ab < nR。ab と (ab * inv mod R)n の下位 64 bit は等しい。
    // 差を取る形にすると、n >= 2^63 でも 129 bit 目の繰り上がりが不要。
    U64 mul(U64 a, U64 b) const {
        const U64 hi = high_product(a, b), sub = high_product(a * b * inv, n);
        return hi - sub + (hi < sub ? n : 0);
    }

    bool is_prime() const {
        U64 d = n - 1;
        int s = 0;
        while (!(d & 1)) {
            d >>= 1;
            ++s;
        }
        auto passes = [&](U64 base) {
            U64 a = mul(base, r2);
            if (a == 0) return true;
            U64 x = one;
            for (U64 k = d; k; k >>= 1) {
                if (k & 1) x = mul(x, a);
                a = mul(a, a);
            }
            if (x == one || x == n - one) return true;
            for (int i = 1; i < s; ++i) {
                x = mul(x, x);
                if (x == n - one) return true;
            }
            return false;
        };
        if (n < (U64(1) << 32)) return passes(2) && passes(7) && passes(61);
        // 決定的 Miller-Rabin の 64 bit 用の底 (https://miller-rabin.appspot.com/)。
        for (U64 a : {2, 325, 9375, 28178, 450775, 9780504, 1795265022})
            if (!passes(a)) return false;
        return true;
    }

    // Pollard の ρ 法。Brent 法で基準点を更新し、差の積で gcd をまとめる。
    U64 split() const {
        U64 seed = U64(std::chrono::steady_clock::now().time_since_epoch().count()) ^ n;
        auto random_residue = [&]() {
            seed += 0x9e3779b97f4a7c15ULL;
            U64 z = (seed ^ (seed >> 30)) * 0xbf58476d1ce4e5b9ULL;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
            return (z ^ (z >> 31)) % (n - 1) + 1;
        };
        auto diff = [](U64 x, U64 y) { return x < y ? y - x : x - y; };
        for (;;) {
            U64 y = random_residue(), c = random_residue();
            auto next = [&](U64 x) { return add(mul(x, x), c); };
            U64 g = 1;
            for (int len = 1; len <= (1 << 18) && g == 1; len *= 2) {
                const U64 x = y;
                const int block = len < 128 ? len : 128;
                for (int i = 0; i < len; i += block) {
                    U64 start = y, product = one;
                    for (int j = 0; j < block; ++j) {
                        y = next(y);
                        product = mul(product, diff(x, y));
                    }
                    // R と n は互いに素なので、Montgomery 表現のまま gcd を取れる。
                    g = std::gcd(product, n);
                    if (g == 1) continue;
                    if (g != n) return g;
                    // 異なる因子を一度に拾った場合はこのブロックだけを調べ直す。
                    for (int j = 0; j < block; ++j) {
                        start = next(start);
                        U64 factor = std::gcd(diff(x, start), n);
                        if (factor > 1 && factor < n) return factor;
                    }
                    break;
                }
            }
        }
    }
};

inline bool is_prime(U64 n) {
    return n == 2 || (n > 2 && (n & 1) && Montgomery(n).is_prime());
}

struct TrialPrime {
    U64 p, inverse, limit;
};

// 1024 未満の奇素数。商が limit 以下なら p で割り切れ、その商も得られる。
inline constexpr auto trial_primes = [] {
    std::array<TrialPrime, 171> primes{};
    int count = 0;
    for (U64 p = 3; p < 1024; p += 2) {
        bool prime = true;
        for (U64 q = 3; q * q <= p; q += 2)
            if (p % q == 0) { prime = false; break; }
        if (prime) primes[count++] = {p, inverse_odd(p), std::numeric_limits<U64>::max() / p};
    }
    return primes;
}();

struct Factors {
    // 小さい順に 16 個の素数を掛けると 2^64 を超える。
    struct Power { U64 prime; int exponent; };
    Power data[15];
    int size = 0;

    const Power* begin() const { return data; }
    const Power* end() const { return data + size; }

    void insert(U64 p, int e) {
        int i = size;
        while (i && data[i - 1].prime > p) --i;
        if (i && data[i - 1].prime == p) {
            data[i - 1].exponent += e;
            return;
        }
        for (int j = size; j > i; --j) data[j] = data[j - 1];
        data[i] = {p, e};
        ++size;
    }

    void collect(U64 n, int e) {
        // 小さい素因数は既に除去済み。平方数は平方根を一度だけ分解する。
        if (n < 128 * 128) return insert(n, e);
        U64 root = U64(std::sqrt(double(n)));
        if (root == (U64(1) << 32) || root * root > n) --root;
        if (root * root == n) return collect(root, 2 * e);
        // 近い二因子なら平方差に一度で分解できる。a = 2^32 でも差は U64 に収まる。
        const U64 a = root + 1, gap = a * a - n;
        const U64 b = U64(std::sqrt(double(gap)));
        if (b * b == gap) {
            collect(a - b, e);
            collect(a + b, e);
            return;
        }
        Montgomery mod(n);
        if (mod.is_prime()) return insert(n, e);
        const U64 d = mod.split();
        collect(d, e);
        collect(n / d, e);
    }

    explicit Factors(U64 n) {
        if (n <= 1) return;
        if (!(n & 1)) {
            int e = 0;
            do { ++e; n >>= 1; } while (!(n & 1));
            insert(2, e);
        }
        for (const auto& t : trial_primes) {
            if (t.p * t.p > n) break;
            if (t.p > 127 && n >= (1 << 20)) {
                collect(n, 1);
                return;
            }
            U64 q = n * t.inverse;
            if (q > t.limit) continue;
            int e = 0;
            do {
                ++e;
                n = q;
                q = n * t.inverse;
            } while (q <= t.limit);
            insert(t.p, e);
        }
        if (n > 1) insert(n, 1);
    }
};

// 64 bit を超える整数型でも上位 bit は切り捨てない。
template<class T>
auto factorize(T n) {
    if constexpr (sizeof(T) <= sizeof(U64)) {
        return Factors(static_cast<U64>(n));
    } else {
        std::vector<std::pair<T, int>> factors;
        for (T p = 2; n > std::numeric_limits<U64>::max() && p <= n / p; p += p == 2 ? 1 : 2) {
            if (n % p != 0) continue;
            int e = 0;
            do { ++e; n /= p; } while (n % p == 0);
            factors.emplace_back(p, e);
        }
        if (n > std::numeric_limits<U64>::max()) {
            factors.emplace_back(n, 1);
        } else {
            for (auto [p, e] : Factors(static_cast<U64>(n))) factors.emplace_back(p, e);
        }
        return factors;
    }
}

} // namespace factorization_detail

#endif // mkreem_detail_factorization_HPP
