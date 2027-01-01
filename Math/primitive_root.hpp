#ifndef MATH_PRIMITIVE_ROOT_HPP
#define MATH_PRIMITIVE_ROOT_HPP

#include "detail/factorization.hpp"

namespace primitive_root_detail {
using U64 = std::uint64_t;

// 二次の相互法則。0 < a < p、p は奇素数。小さい候補では大きい指数の累乗を省ける。
inline bool non_residue(U64 a, U64 p) {
    bool negative = false;
    while (a > 1) {
        const int e = factorization_detail::trailing_zeros(a);
        a >>= e;
        if (e & 1) negative ^= ((p ^ (p >> 1)) & 2) != 0;
        if (a == 1) break;
        negative ^= (a & p & 2) != 0;
        const U64 r = p % a;
        p = a;
        a = r;
    }
    return negative;
}

// x は Montgomery 表現、e >= 1。
template<class Mod>
inline U64 power(const Mod& m, U64 x, U64 e) {
    const int s = factorization_detail::trailing_zeros(e);
    for (int i = 0; i < s; ++i) x = m.mul(x, x);
    U64 y = x;
    for (e >>= s; e >>= 1; ) {
        x = m.mul(x, x);
        if (e & 1) y = m.mul(y, x);
    }
    return y;
}

} // namespace primitive_root_detail

// 法 p は素数。固定した法で多数の判定を行うときは p-1 の分解を使い回す。
class PrimitiveRoot {
    using U64 = std::uint64_t;
    U64 p;
    factorization_detail::Factors factors;
    U64 prefix[16];

    // x = g^((p-1)/prefix[i])。大きい素因数を一つずつ外し、小さい素因数の検査で累乗を共有する。
    template<class Mod>
    bool check_odd(const Mod& m, U64 g) const {
        using primitive_root_detail::power;
        int i = factors.size;
        if (i == 1) return true;
        U64 x = power(m, m.mul(g, m.r2), (p - 1) / prefix[i]);
        while (i > 2) {
            --i;
            if (m.norm(power(m, x, prefix[i])) == m.one) return false;
            x = power(m, x, factors.data[i].prime);
        }
        return m.norm(x) != m.one;
    }

    template<class Mod>
    U64 find(const Mod& m) const {
        // p ≡ 3 (mod 4) なら ±g の片方が平方非剰余。奇素因数の検査は符号に依存しない。
        auto try_root = [&](U64 g) -> U64 {
            if (p & 2) {
                if (!check_odd(m, g)) return 0;
                return primitive_root_detail::non_residue(g, p) ? g : p - g;
            }
            return primitive_root_detail::non_residue(g, p) && check_odd(m, g) ? g : 0;
        };
        for (U64 g = 2; g < p && g < 8; ++g)
            if (U64 r = try_root(g)) return r;

        // 最小原始根が大きい法を考慮し、残りの区間は法ごとに開始点をずらして一巡する。
        if (p > 8) {
            const U64 start = 8 + factorization_detail::high_product(p * 0x9e3779b97f4a7c15ULL, p - 8);
            U64 g = start;
            do {
                if (U64 r = try_root(g)) return r;
                if (++g == p) g = 8;
            } while (g != start);
        }
        return 0;
    }

    template<class Mod>
    U64 order(const Mod& m, U64 a) const {
        using primitive_root_detail::power;
        const U64 x = m.mul(a, m.r2);
        U64 d = p - 1;
        for (auto [q, e] : factors) {
            // q の冪をすべて外し、位数の倍数になるまで q を戻す。
            U64 b = q;
            for (int i = 1; i < e; ++i) b *= q;
            d /= b;
            U64 y = power(m, x, d);
            while (m.norm(y) != m.one) {
                d *= q;
                if (--e == 0) break;
                y = power(m, y, q);
            }
        }
        return d;
    }

public:
    explicit PrimitiveRoot(U64 prime) : p(prime), factors(prime - 1) {
        prefix[1] = 1;
        for (int i = 1; i < factors.size; ++i)
            prefix[i + 1] = prefix[i] * factors.data[i].prime;
    }

    // 原始根を 1 つ返す。最小とは限らない。
    U64 get() const {
        if (p == 2) return 1;
        if (p < (U64(1) << 60)) return find(factorization_detail::LazyMontgomery(p));
        return find(factorization_detail::Montgomery(p));
    }

    bool is_primitive_root(U64 g) const {
        if (g >= p) g %= p;
        if (p == 2) return g == 1;
        if (!g || !primitive_root_detail::non_residue(g, p)) return false;
        if (p < (U64(1) << 60)) return check_odd(factorization_detail::LazyMontgomery(p), g);
        return check_odd(factorization_detail::Montgomery(p), g);
    }

    // 0 mod p の場合は位数が存在しないので 0 を返す。
    U64 multiplicative_order(U64 a) const {
        if (a >= p) a %= p;
        if (a <= 1) return a;
        if (a == p - 1) return 2;
        if (p < (U64(1) << 60)) return order(factorization_detail::LazyMontgomery(p), a);
        return order(factorization_detail::Montgomery(p), a);
    }
};

inline std::uint64_t primitive_root(std::uint64_t p) {
    // 同じ法への連続した問い合わせでは分解も探索も繰り返さない。
    static thread_local std::uint64_t last = 0, root = 0;
    if (p != last) {
        root = PrimitiveRoot(p).get();
        last = p;
    }
    return root;
}

inline bool is_primitive_root(std::uint64_t g, std::uint64_t p) {
    return PrimitiveRoot(p).is_primitive_root(g);
}

inline std::uint64_t multiplicative_order(std::uint64_t a, std::uint64_t p) {
    return PrimitiveRoot(p).multiplicative_order(a);
}

#endif // MATH_PRIMITIVE_ROOT_HPP
