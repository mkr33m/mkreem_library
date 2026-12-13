#ifndef Binom_HPP
#define Binom_HPP

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "../Others/macros.hpp"
#include "extended_gcd.hpp"

// 対称性で k を半分以下にすると、途中の二項係数も単調に増える。
inline std::optional<ll> try_binom_exact(ll n, ll k) {
    if (k < 0 || k > n) return 0LL;
    k = std::min(k, n - k);
    ll x = 1;
    for (ll i = 1; i <= k; ++i) {
        __int128 next = __int128(x) * (n - i + 1) / i;
        if (next > std::numeric_limits<ll>::max()) return std::nullopt;
        x = ll(next);
    }
    return x;
}

inline ll binom_exact(ll n, ll k) {
    auto x = try_binom_exact(n, k);
    if (!x) throw std::overflow_error("binomial coefficient exceeds long long");
    return *x;
}

namespace binom_detail {

inline ll sum(ll a, ll b) {
    if (a > std::numeric_limits<ll>::max() - b) throw std::overflow_error("binomial index");
    return a + b;
}

inline int index(ll n) {
    if (n < 0) throw std::invalid_argument("negative table index");
    if (n > std::numeric_limits<int>::max()) throw std::length_error("binomial table index");
    return int(n);
}

struct Integer {
    using T = ll;
    ll value(ll x) const { return x; }
    ll mul(ll x, ll y) const {
        if (x && y > std::numeric_limits<ll>::max() / x) throw std::overflow_error("integer product");
        return x * y;
    }
    ll sub(ll x, ll y) const { return x - y; }
    ll step(ll x, int sign) const { return sign > 0 ? sum(x, 1) : x - 1; }
};

struct Modular {
    using T = ll;
    ll m;
    explicit Modular(ll modulus) : m(modulus) {
        if (m < 1) throw std::invalid_argument("nonpositive modulus");
    }
    ll mod() const { return m; }
    ll value(ll x) const { return x < m ? x : x % m; }
    // 引数は [0,m) の代表元。32 bit の法では 64 bit の積で足りる。
    ll mul(ll x, ll y) const {
        if (m <= std::numeric_limits<std::uint32_t>::max())
            return ll(std::uint64_t(x) * y % std::uint64_t(m));
        return ll(__int128(x) * y % m);
    }
    ll sub(ll x, ll y) const { return x < y ? m - (y - x) : x - y; }
    ll step(ll x, int sign) const {
        if (sign > 0) return x == m - 1 ? 0 : x + 1;
        return x == 0 ? m - 1 : x - 1;
    }
    ll inverse(ll a) const {
        ll x, y;
        if (extended_gcd(a, m, x, y) != 1) throw std::domain_error("noninvertible residue");
        return x < 0 ? x + m : x;
    }
};

template<class T, class = void>
struct HasMod : std::false_type {};
template<class T>
struct HasMod<T, std::void_t<decltype(T::mod())>> : std::true_type {};

template<class Mint>
struct Residue {
    using T = Mint;
    static ll modulus() {
        if constexpr (HasMod<T>::value) return T::mod();
        return 0; // mod() を持たない既存の剰余型にも対応
    }
    ll initial = modulus();
    ll mod() const {
        if (modulus() != initial) throw std::logic_error("modulus changed after construction");
        return initial;
    }
    T value(ll x) const { return T(x); }
    T mul(const T& x, const T& y) const { return x * y; }
    T sub(const T& x, const T& y) const { return x - y; }
    T step(const T& x, int sign) const { return x + T(sign); }
    T inverse(T x) const { return x.inv(); }
};

// 整数版と剰余版で共通の組合せ操作。
template<class Derived, class Ops>
class Counting {
protected:
    using T = typename Ops::T;
    Ops op;
    explicit Counting(Ops ops) : op(ops) {}
    T zero() const { return op.value(0); }
    T one() const { return op.value(1); }

private:
    mutable std::vector<T> derangements;
    const Derived& self() const { return static_cast<const Derived&>(*this); }

public:
    T operator()(ll n, ll k) const { return self().comb(n, k); }
    T val(int n, int k) const { return self().comb(n, k); }

    T hom(ll n, ll k) const {
        if (n < 0 || k < 0) return zero();
        if (k == 0) return one();
        return n == 0 ? zero() : self().comb(sum(n, k - 1), k);
    }
    T stars_and_bars(ll n, ll k) const { return hom(k, n); }
    T positive_compositions(ll n, ll k) const {
        if (n < 0 || k < 0) return zero();
        if (k == 0) return n == 0 ? one() : zero();
        return self().comb(n - 1, k - 1);
    }
    T lattice_paths(ll x, ll y) const {
        return x < 0 || y < 0 ? zero() : self().comb(sum(x, y), x);
    }
    // A が B を一度も下回らない並べ方。反射原理で割り算を避ける。
    T ballot(ll a, ll b) const {
        if (a < b || b < 0) return zero();
        ll n = sum(a, b);
        return op.sub(self().comb(n, b), self().comb(n, b - 1));
    }
    T catalan(ll n) const { return ballot(n, n); }

    T multinomial(const std::vector<int>& counts) const {
        for (int c : counts) if (c < 0) return zero();
        T result = one();
        ll n = 0;
        for (int c : counts) {
            n = sum(n, c);
            result = op.mul(result, self().comb(n, c));
        }
        return result;
    }

    // D_i = i D_{i-1} + (-1)^i。逆元を必要としない独立の表。
    T derangement(int n) const {
        if (n < 0) return zero();
        if constexpr (!std::is_same_v<Ops, Integer>) op.mod();
        if (derangements.empty()) derangements.push_back(one());
        while (derangements.size() <= std::size_t(n)) {
            ll i = ll(derangements.size());
            derangements.push_back(op.step(op.mul(derangements.back(), op.value(i)), i % 2 ? -1 : 1));
        }
        return derangements[n];
    }

    std::vector<T> row(int n) const {
        if (n < 0) return {};
        self().ensure(n);
        std::vector<T> result;
        result.reserve(std::size_t(n) + 1);
        for (ll k = 0; k <= n; ++k) result.push_back(self().comb(n, k));
        return result;
    }
    std::vector<T> column(int k, int n) const {
        if (n < 0) return {};
        self().ensure(n);
        std::vector<T> result;
        result.reserve(std::size_t(n) + 1);
        for (ll i = 0; i <= n; ++i) result.push_back(self().comb(i, k));
        return result;
    }

    T perm_large(ll n, ll k) const {
        if (k < 0 || k > n) return zero();
        T result = one();
        for (ll i = 0; i < k; ++i) result = op.mul(result, op.value(n - i));
        return result;
    }
    T hom_large(ll n, ll k) const {
        if (n < 0 || k < 0) return zero();
        if (k == 0) return one();
        if (n == 0) return zero();
        return self().comb_large(sum(n, k - 1), k);
    }
    T falling(ll n, ll k) const { return self().perm(n, k); }
    T rising(ll n, ll k) const {
        if (n < 0 || k < 0) return zero();
        if (k == 0) return one();
        return n == 0 ? zero() : falling(sum(n, k - 1), k);
    }
};

} // namespace binom_detail

struct Binom : binom_detail::Counting<Binom, binom_detail::Integer> {
private:
    // 第 n 行では k <= n/2 のみを連続して格納する。
    mutable std::vector<ll> table{1};
    mutable int limit = 0;
    static int offset(int n) { return (n + 1) * (n + 1) / 4; }
    ll at(int n, int k) const { return table[offset(n) + std::min(k, n - k)]; }

public:
    Binom() : Counting(binom_detail::Integer{}) {}
    Binom(const int& n) : Binom() { ensure(n); }

    int max_n() const { return limit; }
    void ensure(ll n) const {
        if (n < 0) throw std::invalid_argument("negative Pascal table index");
        if (n > 66) throw std::overflow_error("use binom_exact for n > 66");
        while (limit < n) {
            int i = limit + 1;
            table.push_back(1);
            for (int j = 1; j <= i / 2; ++j)
                table.push_back(at(i - 1, j - 1) + at(i - 1, j));
            limit = i;
        }
    }
    ll comb(ll n, ll k) const {
        if (k < 0 || k > n) return 0;
        ensure(n);
        return at(int(n), int(k));
    }
    ll comb_large(ll n, ll k) const { return binom_exact(n, k); }
    ll perm(ll n, ll k) const { return perm_large(n, k); }
    ll fact(ll n) const {
        if (n < 0) throw std::invalid_argument("negative factorial");
        return perm(n, n);
    }
};

namespace binom_detail {

template<class Ops>
class Factorials : public Counting<Factorials<Ops>, Ops> {
    using Base = Counting<Factorials<Ops>, Ops>;
    using T = typename Ops::T;
    using Base::op;
    mutable std::vector<T> fac, ifac;

    // 余分に確保する部分で初めて非可逆になる場合は、直前で伸長を止める。
    void grow(int n, ll m) const {
        int old = max_n();
        ll end = n;
        if (m) {
            end = std::min<ll>({std::max(n * 1LL, old * 2LL), m - 1, std::numeric_limits<int>::max()});
            for (ll d = std::max(2LL, old + 1LL); d <= end && d * d <= m; ++d) {
                if (m % d == 0) {
                    end = d - 1;
                    break;
                }
            }
            if (n > end) throw std::domain_error("factorial is not invertible");
        }
        auto count = std::size_t(end) + 1;
        fac.resize(count, this->zero());
        try {
            for (ll i = old + 1LL; i <= end; ++i) fac[i] = op.mul(fac[i - 1], op.value(i));
            T last = op.inverse(fac[end]);
            ifac.resize(count, this->zero());
            ifac[end] = last;
            for (ll i = end; i > old + 1LL; --i) ifac[i - 1] = op.mul(ifac[i], op.value(i));
        } catch (...) {
            fac.erase(fac.begin() + (old + 1LL), fac.end());
            ifac.erase(ifac.begin() + (old + 1LL), ifac.end());
            throw;
        }
    }

protected:
    Factorials(int n, Ops ops) : Base(ops), fac{this->one()}, ifac{this->one()} {
        if (op.mod() == 1) throw std::invalid_argument("factorial modulus must exceed one");
        ensure(n);
    }

public:
    int max_n() const { return int(fac.size() - 1); }
    ll mod() const { return op.mod(); }
    void ensure(ll n) const {
        ll m = mod();
        if (n >= 0 && n <= max_n()) return;
        grow(index(n), m);
    }

    T fact(ll n) const {
        ensure(n);
        return fac[n];
    }
    T inv_fact(ll n) const {
        ensure(n);
        return ifac[n];
    }
    T inv(ll n) const {
        if (n <= 0) throw std::domain_error("expected a positive index");
        ensure(n);
        return op.mul(fac[n - 1], ifac[n]);
    }
    T comb(ll n, ll k) const {
        if (k < 0 || k > n) return this->zero();
        ensure(n);
        return op.mul(fac[n], op.mul(ifac[k], ifac[n - k]));
    }
    T inv_comb(ll n, ll k) const {
        if (k < 0 || k > n) throw std::domain_error("zero binomial coefficient");
        ensure(n);
        return op.mul(ifac[n], op.mul(fac[k], fac[n - k]));
    }
    T perm(ll n, ll k) const {
        if (k < 0 || k > n) return this->zero();
        ensure(n);
        return op.mul(fac[n], ifac[n - k]);
    }
    T comb_large(ll n, ll k) const {
        if (k < 0 || k > n) return this->zero();
        k = std::min(k, n - k);
        ensure(k);
        return op.mul(this->perm_large(n, k), ifac[k]);
    }

    // 法が素数のとき、必要になった桁の範囲だけ前計算する。
    T lucas(ll n, ll k) const {
        if (k < 0 || k > n) return this->zero();
        ll p = mod();
        if (p < 2) throw std::invalid_argument("lucas requires a known prime modulus");
        T result = this->one();
        while (k) {
            ll a = n % p, b = k % p;
            if (b > a) return this->zero();
            if (b && b != a) result = op.mul(result, comb(a, b));
            n /= p;
            k /= p;
        }
        return result;
    }
};

} // namespace binom_detail

template<class T>
struct BinomMod : binom_detail::Factorials<binom_detail::Residue<T>> {
    BinomMod(int n = 0) : binom_detail::Factorials<binom_detail::Residue<T>>(n, {}) {}
};

struct BinomModLL : binom_detail::Factorials<binom_detail::Modular> {
    BinomModLL(int n = 0, ll mod = 998244353) : Factorials(n, binom_detail::Modular(mod)) {}
};

#endif // Binom_HPP
