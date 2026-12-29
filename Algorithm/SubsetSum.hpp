#ifndef MKREEM_SUBSET_SUM_HPP
#define MKREEM_SUBSET_SUM_HPP

#include "../DataStructure/DynamicBitset.hpp"
#include <algorithm>
#include <climits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace subset_sum_detail {

enum class Query { All, Exists, Max, Indices };

template<Query query, class T>
auto solve(const std::vector<T>& a, int limit) {
    static_assert(std::is_integral_v<T>, "subset sum requires integer weights");
    if (limit < 0) throw std::invalid_argument("subset sum: negative limit");
    if (limit == INT_MAX || a.size() > std::size_t(INT_MAX))
        throw std::length_error("subset sum: size exceeds int");

    using Weight = std::common_type_t<T, int>;
    constexpr bool restore = query == Query::Indices;
    // 一覧では元の和を添字に使う。単一の問い合わせでは最大公約数で圧縮する。
    int g = query == Query::All ? 1 : 0;
    int largest = 0, exact = -1;
    long long sum = 0;
    for (int i = 0; i < int(a.size()); ++i) {
        const Weight x = a[i];
        if constexpr (std::is_signed_v<T>)
            if (x < 0) throw std::invalid_argument("subset sum: negative weight");
        if (x == 0 || x > Weight(limit)) continue;
        sum += int(x);
        largest = std::max(largest, int(x));
        if (int(x) == limit) exact = i;
        if (g != 1) g = std::gcd(g, int(x));
    }
    if constexpr (query == Query::Max) {
        if (sum <= limit) return int(sum);
        if (exact >= 0) return limit;
    } else if constexpr (query == Query::Exists) {
        if (limit == 0 || exact >= 0 || sum == limit) return true;
        if (sum < limit || limit % g != 0) return false;
    } else if constexpr (restore) {
        if (limit == 0) return std::vector<int>{};
        if (exact >= 0) return std::vector<int>{exact};
        if (sum < limit || limit % g != 0) return std::vector<int>{};
        if (sum == limit) {
            std::vector<int> ans;
            for (int i = 0; i < int(a.size()); ++i)
                if (a[i] && Weight(a[i]) <= Weight(limit)) ans.push_back(i);
            return ans;
        }
    }

    auto value = [&](Weight x) { return x <= Weight(largest) ? int(x) / g : 0; };
    limit /= g;
    DynamicBitset dp(1, true);
    bool dense = true;
    std::vector<int> parent, freq;
    auto add = [&](int x, int take) {
        const int w = x * take;
        // [0, hi] が埋まっていれば、区間がつながる間はシフト不要。
        const int hi = dp.size() - 1;
        const int next = hi + std::min(w, limit - hi);
        dense = dense && w <= hi + 1;
        dp.resize(next + 1, dense);
        if constexpr (restore) parent.resize(next + 1, x);
        if (!dense) {
            if constexpr (restore) {
                // 初めて到達した和だけに、最後に使った値を記録する。
                DynamicBitset added = dp;
                dp.shift_or(w);
                added ^= dp;
                added.for_each_set_bit([&](int s) { parent[s] = x; });
            } else {
                dp.shift_or(w);
            }
        }
        return next == limit && (query == Query::All ? dense : dp.test(limit));
    };

    // 少数の大きな値に対して、復元が不要なら頻度表を作らずに済む。
    const int top = largest / g;
    if (!restore && int(a.size()) < top / 64) {
        for (Weight v : a)
            if (int x = value(v); x && add(x, 1)) break;
    } else {
        freq.resize(top + 1);
        for (Weight v : a) ++freq[value(v)];
        freq[0] = 0;
        bool done = false;
        for (int x = 1; !done && x <= top; ++x) {
            if (!freq[x]) continue;
            const int count = std::min(freq[x], limit / x);
            // 同じ値を 1, 2, 4, ..., 残りの個数に分け、各束を一度だけ使う。
            for (int used = 0; !done && used < count; ) {
                const int take = std::min(used + 1, count - used);
                done = add(x, take);
                used += take;
            }
        }
    }
    if constexpr (query == Query::All) {
        dp.resize(limit + 1);
        return dp;
    } else if constexpr (query == Query::Max) {
        return dp.find_last() * g;
    } else if constexpr (query == Query::Exists) {
        return dp.size() > limit && dp.test(limit);
    } else {
        std::vector<int> ans;
        if (dp.size() <= limit || !dp.test(limit)) return ans;
        // x の束は連続して処理し、0..count 個をすべて表せる。
        // 初めて s を作れたとき s-x も作れるので、1 個ずつさかのぼれる。
        std::fill(freq.begin(), freq.end(), 0);
        while (limit > 0) {
            const int x = parent[limit];
            ++freq[x];
            limit -= x;
        }
        for (int i = 0; i < int(a.size()); ++i) {
            const int x = value(a[i]);
            if (freq[x] > 0) {
                ans.push_back(i);
                --freq[x];
            }
        }
        return ans;
    }
}

} // namespace subset_sum_detail

// 各要素を高々 1 回使って作れる和を、0 から limit まで返す。
template<class T>
DynamicBitset subset_sum(const std::vector<T>& a, int limit) {
    return subset_sum_detail::solve<subset_sum_detail::Query::All>(a, limit);
}

template<class T>
bool subset_sum_exists(const std::vector<T>& a, int target) {
    return subset_sum_detail::solve<subset_sum_detail::Query::Exists>(a, target);
}

template<class T>
int subset_sum_max(const std::vector<T>& a, int limit) {
    return subset_sum_detail::solve<subset_sum_detail::Query::Max>(a, limit);
}

// 元の添字を昇順で返す。作れない場合と target == 0 の場合は空。
template<class T>
std::vector<int> subset_sum_indices(const std::vector<T>& a, int target) {
    return subset_sum_detail::solve<subset_sum_detail::Query::Indices>(a, target);
}

#endif // MKREEM_SUBSET_SUM_HPP
