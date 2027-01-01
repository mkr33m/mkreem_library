#include "../Math/primitive_root.hpp"
#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <numeric>
#include <random>

namespace {
using U = std::uint64_t;

U brute_order(U a, U p) {
    if (a % p == 0) return 0;
    U x = 1;
    for (U k = 1; k < p; ++k) {
        x = x * a % p;
        if (x == 1) return k;
    }
    return 0;
}

U pow_ref(U x, U n, U p) {
    U y = 1;
    for (; n; n >>= 1) {
        if (n & 1) y = __uint128_t(y) * x % p;
        x = __uint128_t(x) * x % p;
    }
    return y;
}

void check_large(U p, std::initializer_list<U> primes) {
    const PrimitiveRoot group(p);
    const U g = group.get();
    assert(0 < g && g < p);
    assert(is_primitive_root(g, p));
    assert(multiplicative_order(g, p) == p - 1);
    U rest = p - 1;
    for (U q : primes) {
        assert(rest % q == 0);
        do { rest /= q; } while (rest % q == 0);
        const U x = pow_ref(g, (p - 1) / q, p);
        assert(x != 1 && group.multiplicative_order(x) == q);
        assert(!group.is_primitive_root(x));
    }
    assert(rest == 1);
    assert(group.multiplicative_order(p - 1) == 2);
    assert(group.multiplicative_order(UINT64_MAX) == group.multiplicative_order(UINT64_MAX % p));
    assert(!is_primitive_root(p, p) && multiplicative_order(p, p) == 0);
    std::mt19937_64 rng(p);
    for (int i = 0; i < 200; ++i) {
        const U k = rng();
        const U a = pow_ref(g, k, p);
        const U ord = (p - 1) / std::gcd(p - 1, k);
        assert(group.multiplicative_order(a) == ord);
        assert(group.is_primitive_root(a) == (ord == p - 1));
    }
}
} // namespace

int main() {
    for (U p = 2; p <= 503; ++p) {
        bool prime = true;
        for (U d = 2; d * d <= p; ++d) if (p % d == 0) prime = false;
        if (!prime) continue;
        const U g = primitive_root(p);
        assert(0 < g && g < p && brute_order(g, p) == p - 1);
        const PrimitiveRoot group(p);
        assert(brute_order(group.get(), p) == p - 1);
        for (U a = 0; a <= 2 * p; ++a) {
            const U k = brute_order(a, p);
            assert(multiplicative_order(a, p) == k);
            assert(is_primitive_root(a, p) == (k == p - 1));
            assert(group.multiplicative_order(a) == k);
            assert(group.is_primitive_root(a) == (k == p - 1));
        }
    }
    assert(!is_primitive_root(3, 41)); // 平方非剰余だが位数は 8
    check_large(65537, {2});
    check_large(998244353, {2, 7, 17});
    check_large(1000000007, {2, 500000003});
    check_large(18446744069414584321ULL, {2, 3, 5, 17, 257, 65537});
    check_large(18446744073709551557ULL, {2, 11, 137, 547, 5594472617641ULL});
}
