#ifndef Inversion_HPP
#define Inversion_HPP

#include <algorithm>
#include <utility>
#include <vector>
#include "Compression.hpp"
#include "../DataStructure/FenwickTree.hpp"

namespace inversion_detail {
inline long long count(const std::vector<int>& ids) {
    const int n = compression_detail::size_of(ids.size());
    if (!n) return 0;
    FenwickTree<int> freq(1 + *std::max_element(ids.begin(), ids.end()));
    long long result = 0;
    for (int i = n; i-- > 0;) {
        result += freq.sum(ids[i]);
        freq.add(ids[i], 1);
    }
    return result;
}

template<class T, class F>
auto with_ids(const std::vector<T>& a, F f) {
    if constexpr (std::is_same_v<T, int>) {
        if (std::all_of(a.begin(), a.end(), [&](int x) {
                return static_cast<unsigned>(x) < a.size();
            })) return f(a);
    }
    return f(compress(a));
}
} // namespace inversion_detail

template<class T>
long long inversion_count(const std::vector<T>& a) {
    if (std::is_sorted(a.begin(), a.end())) return 0;
    return inversion_detail::with_ids(a, inversion_detail::count);
}

struct InversionCounts {
    // i を右端・左端とする転倒の個数。
    std::vector<int> greater_left, smaller_right;
    long long total = 0;
};

template<class T>
InversionCounts inversion_counts(const std::vector<T>& a) {
    return inversion_detail::with_ids(a, [](const std::vector<int>& ids) {
        const int n = compression_detail::size_of(ids.size());
        InversionCounts result{std::vector<int>(n), std::vector<int>(n)};
        if (!n) return result;
        int m = 1 + *std::max_element(ids.begin(), ids.end());
        std::vector<int> less(std::size_t(m) + 1);
        for (int x : ids) ++less[x + 1];
        for (int i = 0; i < m; ++i) less[i + 1] += less[i];
        std::vector<int> seen(m);
        FenwickTree<int> freq(m);
        for (int i = 0; i < n; ++i) {
            int x = ids[i], lower = freq.sum(x);
            result.greater_left[i] = i - lower - seen[x]++;
            result.smaller_right[i] = less[x] - lower;
            result.total += result.greater_left[i];
            freq.add(x, 1);
        }
        return result;
    });
}

template<class T>
std::vector<long long> rotation_inversions(const std::vector<T>& a) {
    return inversion_detail::with_ids(a, [](const std::vector<int>& ids) {
        const int n = compression_detail::size_of(ids.size());
        std::vector<long long> result(n);
        if (!n) return result;
        std::vector<int> less(2 + std::size_t(*std::max_element(ids.begin(), ids.end())));
        for (int x : ids) ++less[x + 1];
        for (std::size_t i = 1; i < less.size(); ++i) less[i] += less[i - 1];
        long long inv = inversion_detail::count(ids);
        for (int i = 0; i < n; ++i) {
            result[i] = inv;
            int x = ids[i];
            inv += n - less[x + 1] - less[x];
        }
        return result;
    });
}

// 同じ値は出現順に対応させる。多重集合が一致しない場合は -1。
template<class Sequence>
long long min_adjacent_swaps(const Sequence& a, const Sequence& b) {
    if (a.size() != b.size()) return -1;
    const int n = compression_detail::size_of(a.size());
    using T = typename Sequence::value_type;
    auto [id, keys] = compress_with_values(std::vector<T>(b.begin(), b.end()));
    std::vector<int> next(n), head(keys.size(), -1);
    for (int i = n; i-- > 0;) {
        next[i] = head[id[i]];
        head[id[i]] = i;
    }
    int k = 0;
    for (const auto& x : a) {
        auto it = std::lower_bound(keys.begin(), keys.end(), x);
        if (it == keys.end() || x < *it) return -1;
        int& p = head[it - keys.begin()];
        if (p < 0) return -1;
        id[k++] = p;
        p = next[p];
    }
    return inversion_detail::count(id);
}

#endif // Inversion_HPP
