#ifndef osa_k_HPP
#define osa_k_HPP

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#include "detail/divisors.hpp"

struct osa_k {
private:
    using ll = long long;
    // 合成数の最小素因数は平方根以下なので、32 ビット int なら 16 ビットで足りる。
    using StoredFactor = std::conditional<
        (std::numeric_limits<int>::digits <= 32), std::uint_least16_t, int>::type;
    // 添字 i / 2 に奇数 i の最小素因数を格納する。素数と 1 は 0 のまま。
    std::vector<StoredFactor> min_factor;
    int upper_limit;

    struct FactorPower {
        int prime, exponent;
    };
    // 素因数はすべて 2 以上なので、この個数を超えることはない。
    static constexpr int max_factors = std::numeric_limits<int>::digits;

    static std::size_t table_size(ll n) {
        if (n < 0 || n >= std::numeric_limits<int>::max())
            throw std::length_error("osa_k: invalid limit");
        return (static_cast<std::size_t>(n) + 1) / 2;
    }

    int factorize_into(ll value, FactorPower (&factors)[max_factors]) const {
        if (value < 1 || value > upper_limit)
            throw std::out_of_range("osa_k: value outside sieve");
        unsigned n = static_cast<unsigned>(value);
        int count = 0;
        if ((n & 1) == 0) {
#if defined(__GNUC__) || defined(__clang__)
            const int exponent = __builtin_ctz(n);
            n >>= exponent;
#else
            int exponent = 0;
            do {
                n >>= 1;
                ++exponent;
            } while ((n & 1) == 0);
#endif
            factors[count++] = {2, exponent};
        }
        unsigned p = min_factor[n / 2];
        while (p) {
            int exponent = 0;
            unsigned next;
            do {
                n /= p;
                ++exponent;
                next = min_factor[n / 2];
            } while (next == p);
            // 素数そのものは表で 0。最後に残った同じ素数もまとめる。
            if (n == p) {
                factors[count++] = {static_cast<int>(p), exponent + 1};
                return count;
            }
            factors[count++] = {static_cast<int>(p), exponent};
            p = next;
        }
        if (n > 1) factors[count++] = {static_cast<int>(n), 1};
        return count;
    }

public:
    // 奇数の合成数をそれぞれ一度だけ書く線形ふるい。
    osa_k(ll N) : min_factor(table_size(N)), upper_limit(static_cast<int>(N)) {
        // 最小素因数が 3, 5 のものは、9+6k と 25+30k, 35+30k。
        const std::size_t size = min_factor.size();
        for (std::size_t i = 4; i < size; i += 3) min_factor[i] = 3;
        for (std::size_t i = 12; i < size; i += 15) min_factor[i] = 5;
        for (std::size_t i = 17; i < size; i += 15) min_factor[i] = 5;

        std::vector<int> primes;
        const int limit = upper_limit / 7;
        for (int i = 7; i <= limit; i += 2) {
            const int smallest = min_factor[i / 2];
            if (smallest == 3 || smallest == 5) continue;
            if (!smallest && static_cast<ll>(i) * i <= N) primes.push_back(i);
            for (int p : primes) {
                const ll product = static_cast<ll>(i) * p;
                if (product > N) break;
                min_factor[product / 2] = static_cast<StoredFactor>(p);
                if (p == smallest) break;
            }
        }
    }

    // 構築時の上限以下の n に対し、既存の最小素因数表を再利用する。
    std::vector<int> primes_up_to(int n) const {
        if (n < 0 || n > upper_limit)
            throw std::out_of_range("sieve too small");
        if (n < 2) return {};
        const std::size_t end = (static_cast<std::size_t>(n) + 1) / 2;
        const auto count = std::count(min_factor.begin() + 1, min_factor.begin() + end, 0);
        // 末尾に 1 個余裕を持たせ、合成数なら同じ場所を次の候補で上書きする。
        std::vector<int> primes(count + 2);
        primes[0] = 2;
        std::size_t pos = 1;
        for (std::size_t i = 1; i < end; ++i) {
            primes[pos] = static_cast<int>(2 * i + 1);
            pos += !min_factor[i];
        }
        primes.pop_back();
        return primes;
    }

    void prime_factorize_into(ll N, std::vector<std::pair<ll, ll>>& out) const {
        FactorPower factors[max_factors];
        const int count = factorize_into(N, factors);
        out.clear();
        out.reserve(count);
        for (int i = 0; i < count; ++i) {
            out.emplace_back(factors[i].prime, factors[i].exponent);
        }
    }

    std::vector<std::pair<ll, ll>> prime_factorize(ll N) {
        std::vector<std::pair<ll, ll>> ret;
        prime_factorize_into(N, ret);
        return ret;
    }

    // idx 以降の素因数を使った約数を、従来の dfs 順で末尾に追加する。
    void dfs(std::vector<std::pair<ll, ll>>& pf_N, std::vector<ll>& divs_N, ll div = 1, int idx = 0) {
        if (idx == static_cast<int>(pf_N.size())) {
            divs_N.emplace_back(div);
            return;
        }
        const auto [prime, exponent] = pf_N[idx];
        dfs(pf_N, divs_N, div, idx + 1);
        for (ll i = 0; i < exponent; ++i) {
            div *= prime;
            dfs(pf_N, divs_N, div, idx + 1);
        }
    }

    void enum_divisors_into(ll N, std::vector<ll>& out) const {
        FactorPower factors[max_factors];
        const int count = factorize_into(N, factors);
        divisors_detail::sorted_divisors_into(factors, factors + count, out);
    }

    // 正の約数を昇順に返す。
    std::vector<ll> enum_divisors(ll N) {
        std::vector<ll> ret;
        enum_divisors_into(N, ret);
        return ret;
    }

    void enum_divisors_unsorted_into(ll N, std::vector<ll>& out) const {
        FactorPower factors[max_factors];
        const int count = factorize_into(N, factors);
        std::size_t total = 1;
        for (int i = 0; i < count; ++i) total *= factors[i].exponent + 1;
        out.resize(total);
        out[0] = 1;
        std::size_t size = 1;
        // 大きい素因数から展開すると、従来の dfs と同じ順番になる。
        for (int i = count - 1; i >= 0; --i) {
            const std::size_t added = size * factors[i].exponent;
            for (std::size_t j = 0; j < added; ++j)
                out[size + j] = out[j] * factors[i].prime;
            size += added;
        }
    }

    std::vector<ll> enum_divisors_unsorted(ll N) {
        std::vector<ll> ret;
        enum_divisors_unsorted_into(N, ret);
        return ret;
    }
};

#endif // osa_k_HPP
