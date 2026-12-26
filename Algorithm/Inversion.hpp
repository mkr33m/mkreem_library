#ifndef Inversion_HPP
#define Inversion_HPP

#include <algorithm>
#include <array>
#include <numeric>
#include <type_traits>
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

// 小さな値域では固定長の接頭辞表をまとめて更新する。
template<int M, class Record>
long long count_small(const std::vector<int>& ids, Record record) {
    std::array<int, M> less{};
    long long result = 0;
    for (int i = int(ids.size()); i-- > 0;) {
        int x = ids[i];
        result += less[x];
        record(i, x, less[x]);
        for (int j = 0; j < M; ++j) less[j] += x < j;
    }
    return result;
}

// 右から走査し、右側にある狭義に小さい要素の個数を記録する。
template<class Record>
long long count_with_right(const std::vector<int>& ids, int m, Record record) {
    if (m <= 2) return count_small<2>(ids, record);
    if (m <= 8) return count_small<8>(ids, record);
    if (m <= 16) return count_small<16>(ids, record);
    FenwickTree<int> freq(m);
    long long result = 0;
    for (int i = int(ids.size()); i-- > 0;) {
        int x = ids[i], lower = freq.sum(x);
        result += lower;
        record(i, x, lower);
        freq.add(x, 1);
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

// 文字列などは圧縮と BIT の代わりに添字を安定マージする。
// 右から取るとき、左の未処理分が全て転倒する。
template<class T>
long long merge_count(const std::vector<T>& a, std::vector<int>& order, int* greater_left = nullptr) {
    const int n = compression_detail::size_of(a.size());
    std::iota(order.begin(), order.end(), 0);
    std::vector<int> buf(n / 2);
    long long total = 0;
    auto sort = [&](auto& self, int l, int r) -> void {
        if (r - l <= 1) return;
        int len = (r - l) / 2, mid = l + len;
        self(self, l, mid);
        self(self, mid, r);
        if (!(a[order[mid]] < a[order[mid - 1]])) return;
        std::copy(order.begin() + l, order.begin() + mid, buf.begin());
        int i = 0, j = mid, k = l;
        while (i < len && j < r) {
            if (a[order[j]] < a[buf[i]]) {
                int x = order[j++], add = len - i;
                total += add;
                if (greater_left) greater_left[x] += add;
                order[k++] = x;
            } else {
                order[k++] = buf[i++];
            }
        }
        std::copy(buf.begin() + i, buf.begin() + len, order.begin() + k);
    };
    sort(sort, 0, n);
    return total;
}
} // namespace inversion_detail

template<class T>
long long inversion_count(const std::vector<T>& a) {
    if (std::is_sorted(a.begin(), a.end())) return 0;
    if constexpr (std::is_arithmetic_v<T>) {
        return inversion_detail::with_ids(a, inversion_detail::count);
    } else {
        std::vector<int> order(compression_detail::size_of(a.size()));
        return inversion_detail::merge_count(a, order);
    }
}

struct InversionCounts {
    // i を右端・左端とする転倒の個数。
    std::vector<int> greater_left, smaller_right;
    long long total = 0;
};

template<class T>
InversionCounts inversion_counts(const std::vector<T>& a) {
    const int n = compression_detail::size_of(a.size());
    // 安定ソート後の順位は i - greater_left[i] + smaller_right[i]。
    if constexpr (std::is_arithmetic_v<T>) {
        return inversion_detail::with_ids(a, [n](const std::vector<int>& ids) {
            InversionCounts result{std::vector<int>(n), std::vector<int>(n)};
            if (!n) return result;
            int m = 1 + *std::max_element(ids.begin(), ids.end());
            std::vector<int> end(std::size_t(m) + 1);
            for (int x : ids) ++end[x + 1];
            for (int x = 0; x < m; ++x) end[x + 1] += end[x];
            result.total = inversion_detail::count_with_right(ids, m, [&](int i, int x, int lower) {
                int rank = --end[x + 1];
                result.smaller_right[i] = lower;
                result.greater_left[i] = i - rank + lower;
            });
            return result;
        });
    } else {
        InversionCounts result;
        result.greater_left.resize(n);
        std::vector<int> order(n);
        result.total = inversion_detail::merge_count(a, order, result.greater_left.data());
        result.smaller_right.resize(n);
        for (int rank = 0; rank < n; ++rank) {
            int i = order[rank];
            result.smaller_right[i] = rank - i + result.greater_left[i];
        }
        return result;
    }
}

template<class T>
std::vector<long long> rotation_inversions(const std::vector<T>& a) {
    if constexpr (std::is_arithmetic_v<T>) {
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
    } else {
        const int n = compression_detail::size_of(a.size());
        std::vector<int> order(n);
        long long inv = inversion_detail::merge_count(a, order);
        std::vector<long long> result(n);
        // 同値な要素は [l,r) にまとまり、回転の差分は (n-r)-l。
        for (int l = 0, r; l < n; l = r) {
            r = l + 1;
            while (r < n && !(a[order[l]] < a[order[r]])) ++r;
            for (int j = l; j < r; ++j) result[order[j]] = n - r - l;
        }
        for (auto& delta : result) {
            long long next = inv + delta;
            delta = inv;
            inv = next;
        }
        return result;
    }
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
