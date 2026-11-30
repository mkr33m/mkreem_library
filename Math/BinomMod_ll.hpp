#ifndef binom_mod_ll_HPP
#define binom_mod_ll_HPP

#include <vector>
#include <cassert>

#include "../Others/macros.hpp"
#include "extended_gcd.hpp"

struct BinomModLL {
private:
    int MAX_N;
    ll MOD;
    std::vector<ll> factorial, factorial_inv;

    /**
     * @brief a の mod m における逆元 x を求める
     * a*x == 1 を満たす x を求めたいということは、a*x + b*y == 1 を満たす x を求めたいということ
     */
    ll mod_inverse(ll a, ll m) {
        ll x, y;
        ll g = extended_gcd(a, m, x, y);
        assert(g == 1);
        x %= m;
        return x < 0 ? x + m : x;
    }

    ll mul_mod(ll a, ll b) const {
        return (ll)((__int128)a * b % MOD);
    }

public:
    BinomModLL(int MAX_N = 10000000, ll MOD = 998244353) : MAX_N(MAX_N), MOD(MOD) {
        assert(MAX_N >= 0 && MOD > 1);
        auto count = static_cast<std::size_t>(MAX_N) + 1;
        factorial.resize(count);
        factorial_inv.resize(count);
        factorial[0] = 1;
        for (int i = 0; i < MAX_N; ++i) {
            factorial[i + 1] = mul_mod(factorial[i], i + 1);
        }
        factorial_inv[MAX_N] = mod_inverse(factorial[MAX_N], MOD);
        for (int i = MAX_N - 1; i >= 0; i--) {
            /*
            ((i+1)!)^(-1) ≡ (i+1)^(-1) * (i!)^(-1)
            より、
            (i!)^(-1) == ((i+1)!)^(-1) * (i+1)
            */
            factorial_inv[i] = mul_mod(factorial_inv[i + 1], i + 1);
        }
    }

    ll val(int N, int K) {
        if (N < K || N < 0 || K < 0) {
            return 0;
        }
        assert(N <= MAX_N);
        return mul_mod(factorial[N], mul_mod(factorial_inv[K], factorial_inv[N - K]));
    }
};

#endif //binom_mod_ll_HPP