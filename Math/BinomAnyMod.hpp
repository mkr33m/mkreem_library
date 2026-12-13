#ifndef BinomAnyMod_HPP
#define BinomAnyMod_HPP

#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

#include "Binom.hpp"
#include "prime_factorize_vector.hpp"

// 素数 p に対して n! に含まれる p の指数（Legendre の公式）。
inline ll factorial_valuation(ll n, ll p) {
    if (n < 0 || p < 2) throw std::invalid_argument("expected n >= 0 and p >= 2");
    ll result = 0;
    while ((n /= p) != 0) result += n;
    return result;
}

namespace binom_detail {

// 正の signed 64 bit 全域に対する Miller-Rabin 素数判定。
inline bool is_prime_modulus(ll n) {
    if (n < 2) return false;
    constexpr int bases[] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};
    for (int p : bases) if (n % p == 0) return n == p;
    Modular op(n);
    ll d = n - 1;
    while (d % 2 == 0) d /= 2;
    for (ll a : bases) {
        ll x = 1;
        for (ll i = d; i; i /= 2) {
            if (i % 2) x = op.mul(x, a);
            a = op.mul(a, a);
        }
        if (x == 1) continue;
        for (ll i = d; i < (n - 1) / 2 && x != n - 1; i *= 2) x = op.mul(x, x);
        if (x != n - 1) return false;
    }
    return true;
}

// 大きな半素数で平方根までの試し割りを避ける。積をまとめて gcd を取る。
inline ll split_composite(ll n) {
    if (n % 2 == 0) return 2;
    if (n % 3 == 0) return 3;
    Modular op(n);
    for (ll c = 1; ; c = c == n - 1 ? 1 : c + 1) {
        auto f = [&](ll x) { return op.sub(op.mul(x, x), n - c); };
        ll y = 2;
        for (int len = 1; len <= (1 << 18); len *= 2) {
            ll x = y, product = 1;
            for (int i = 0; i < len; ++i) {
                y = f(y);
                product = op.mul(product, op.sub(x, y));
                if ((i + 1) % 64 == 0 || i + 1 == len) {
                    ll g = std::gcd(product, n);
                    if (g > 1 && g < n) return g;
                    if (g == n) break;
                }
            }
            if (product == 0) break;
        }
    }
}

inline void collect_factors(ll n, std::vector<ll>& primes) {
    if (n <= std::numeric_limits<std::uint32_t>::max()) {
        for (auto [p, e] : prime_factorize_vector(n)) primes.insert(primes.end(), e, p);
    } else if (is_prime_modulus(n)) {
        primes.push_back(n);
    } else {
        ll d = split_composite(n);
        collect_factors(d, primes);
        collect_factors(n / d, primes);
    }
}

} // namespace binom_detail

class BinomPrimePower {
    ll p;
    int exponent;
    binom_detail::Modular op;
    std::vector<ll> powers;
    std::vector<std::uint32_t> unit, inverse_unit;

    static ll modulus(ll p, int e) {
        if (e < 1 || !binom_detail::is_prime_modulus(p))
            throw std::invalid_argument("expected a prime and a positive exponent");
        ll q = 1;
        for (int i = 0; i < e; ++i) {
            if (q > std::numeric_limits<ll>::max() / p) throw std::overflow_error("prime power");
            q *= p;
        }
        return q;
    }

    // 法が大きいときは分子・分母の各因子から p を取り除く。
    ll direct(ll n, ll k) const {
        ll e = factorial_valuation(n, p) - factorial_valuation(k, p) - factorial_valuation(n - k, p);
        if (e >= exponent) return 0;
        ll numerator = powers[e], denominator = 1;
        for (ll i = 1; i <= k; ++i) {
            ll a = n - i + 1, b = i;
            while (a % p == 0) a /= p;
            while (b % p == 0) b /= p;
            numerator = op.mul(numerator, op.value(a));
            denominator = op.mul(denominator, op.value(b));
        }
        return op.mul(numerator, op.inverse(denominator));
    }

public:
    BinomPrimePower(ll prime, int e, int table_limit = 1000000)
        : p(prime), exponent(e), op(modulus(prime, e)) {
        if (table_limit < 0) throw std::invalid_argument("negative table limit");
        powers.push_back(1);
        for (int i = 1; i < exponent; ++i) powers.push_back(powers.back() * p);
        ll q = mod();
        if (q > table_limit) return;
        unit.resize(q);
        inverse_unit.resize(q);
        unit[0] = 1;
        for (ll i = 1; i < q; ++i)
            unit[i] = i % p == 0 ? unit[i - 1] : op.mul(unit[i - 1], i);
        inverse_unit[q - 1] = op.inverse(unit[q - 1]);
        for (ll i = q - 1; i > 0; --i)
            inverse_unit[i - 1] = i % p == 0 ? inverse_unit[i] : op.mul(inverse_unit[i], i);
    }

    ll mod() const { return op.mod(); }
    ll comb(ll n, ll k) const {
        if (k < 0 || k > n) return 0;
        k = std::min(k, n - k);
        if (!k) return 1;
        if (unit.empty()) return direct(n, k);
        ll q = mod(), r = n - k, result = 1;
        int e = 0;
        bool odd = false;
        while (n) {
            // p の倍数を次の段に送り、残りの単元部分を周期 q で処理する。
            // 完全な周期の積は自分自身の逆元なので、周期数の偶奇だけでよい。
            ll a = n % q, b = k % q;
            odd ^= a < b;
            result = op.mul(result, unit[a]);
            result = op.mul(result, inverse_unit[b]);
            result = op.mul(result, inverse_unit[r % q]);
            n /= p;
            k /= p;
            r /= p;
            e += int(n - k - r);
            if (e >= exponent) return 0;
        }
        if (odd) result = op.mul(result, unit.back());
        return op.mul(result, powers[e]);
    }
    ll operator()(ll n, ll k) const { return comb(n, k); }
    ll val(ll n, ll k) const { return comb(n, k); }
};

class BinomAnyMod {
    binom_detail::Modular op;
    std::vector<BinomPrimePower> factors;
    std::vector<ll> weights;

public:
    explicit BinomAnyMod(ll m, int table_limit = 1000000) : op(m) {
        if (table_limit < 0) throw std::invalid_argument("negative table limit");
        std::vector<ll> primes;
        binom_detail::collect_factors(m, primes);
        std::sort(primes.begin(), primes.end());
        for (std::size_t i = 0; i < primes.size();) {
            std::size_t j = i + 1;
            while (j < primes.size() && primes[i] == primes[j]) ++j;
            factors.emplace_back(primes[i], int(j - i), table_limit);
            ll q = factors.back().mod(), t = m / q;
            // CRT の係数は q を法として 1、それ以外の素数冪を法として 0。
            weights.push_back(t * binom_detail::Modular(q).inverse(t % q));
            i = j;
        }
    }

    ll mod() const { return op.mod(); }
    ll comb(ll n, ll k) const {
        if (k < 0 || k > n || mod() == 1) return 0;
        if (factors.size() == 1) return factors.front().comb(n, k);
        ll result = 0;
        for (std::size_t i = 0; i < factors.size(); ++i) {
            ll term = op.mul(weights[i], factors[i].comb(n, k));
            result = result >= mod() - term ? result - (mod() - term) : result + term;
        }
        return result;
    }
    ll operator()(ll n, ll k) const { return comb(n, k); }
    ll val(ll n, ll k) const { return comb(n, k); }
};

#endif // BinomAnyMod_HPP
