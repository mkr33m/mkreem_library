#ifndef osa_k_HPP
#define osa_k_HPP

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

    int factorize_into(int n, FactorPower (&factors)[max_factors]) const {
        int count = 0;
        if ((n & 1) == 0) {
            int exponent = 0;
            do {
                n >>= 1;
                ++exponent;
            } while ((n & 1) == 0);
            factors[count++] = {2, exponent};
        }
        while (n > 1) {
            int prime = min_factor[n / 2];
            if (prime == 0) {
                factors[count++] = {n, 1};
                break;
            }
            int exponent = 0;
            do {
                n /= prime;
                ++exponent;
            } while (min_factor[n / 2] == prime);
            // n が prime そのものになった場合、表では 0 になっている。
            if (n == prime) {
                n = 1;
                ++exponent;
            }
            factors[count++] = {prime, exponent};
        }
        return count;
    }

public:
    /**
     * @remark O(N+1)
     */
    osa_k(ll N) : min_factor((N + 1) / 2), upper_limit(static_cast<int>(N)) {
        std::vector<int> primes;
        // 3 より小さい奇素数はないので、N / 3 を超える i からは合成数を作れない。
        const int limit = static_cast<int>(N / 3);
        for (int i = 3; i <= limit; i += 2) {
            int smallest = min_factor[i / 2];
            if (smallest == 0 && static_cast<ll>(i) * i <= N) {
                primes.push_back(i);
            }
            for (int p : primes) {
                ll product = static_cast<ll>(i) * p;
                if (product > N) {
                    break;
                }
                min_factor[product / 2] = static_cast<StoredFactor>(p);
                if (p == smallest) {
                    break;
                }
            }
        }
    }

    // 構築時の上限以下の n に対し、既存の最小素因数表を再利用する。
    std::vector<int> primes_up_to(int n) const {
        if (n < 0 || n > upper_limit)
            throw std::out_of_range("sieve too small");
        std::vector<int> primes;
        if (n >= 2) primes.push_back(2);
        for (std::size_t i = 3; i <= std::size_t(n); i += 2)
            if (!min_factor[i / 2]) primes.push_back(static_cast<int>(i));
        return primes;
    }

    /**
     * @rem O(log(N))
     */
    std::vector<std::pair<ll, ll>> prime_factorize(ll N) {
        FactorPower factors[max_factors];
        int count = factorize_into(static_cast<int>(N), factors);
        std::vector<std::pair<ll, ll>> ret;
        ret.reserve(count);
        for (int i = 0; i < count; ++i) {
            ret.emplace_back(factors[i].prime, factors[i].exponent);
        }
        return ret;
    }

    /**
     * @brief Nの素因数の結果から、Nの約数を列挙する
     * @param idx 何番目の素因数を見ているか
     * @remark 列挙する約数の個数に比例する時間（各指数は正）
     */
    void dfs(std::vector<std::pair<ll, ll>>& pf_N, std::vector<ll>& divs_N, ll div = 1, int idx = 0) {
        if (idx == (int)pf_N.size()) {
            divs_N.emplace_back(div);
            return;
        }

        ll mult = 1;
        for (int i = 0; i <= pf_N[idx].second; i++) {// idx番目の素因数を何個含む約数か
            dfs(pf_N, divs_N, div * mult, idx + 1);
            mult *= pf_N[idx].first;
        }
    }

    // 正の約数を昇順に返す。
    std::vector<ll> enum_divisors(ll N) {
        FactorPower factors[max_factors];
        int count = factorize_into(static_cast<int>(N), factors);
        return divisors_detail::sorted_divisors<ll>(factors, factors + count);
    }

    // 従来の enum_divisors と同じ dfs 順で返す。
    std::vector<ll> enum_divisors_unsorted(ll N) {
        FactorPower factors[max_factors];
        int count = factorize_into(static_cast<int>(N), factors);
        std::size_t total = 1;
        for (int i = 0; i < count; ++i) {
            total *= factors[i].exponent + 1;
        }
        std::vector<ll> divs_N(total);
        divs_N[0] = 1;
        std::size_t size = 1;
        // 大きい素因数から展開すると、従来の dfs と同じ順番になる。
        for (int i = count - 1; i >= 0; --i) {
            const std::size_t added = size * factors[i].exponent;
            for (std::size_t j = 0; j < added; ++j)
                divs_N[size + j] = divs_N[j] * factors[i].prime;
            size += added;
        }
        return divs_N;
    }
};

#endif // osa_k_HPP
