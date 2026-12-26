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
// 小さな値域では固定長の接頭辞表をまとめて更新する。
template<int M, class Id, class Record>
long long count_small(int n, Id id, Record record) {
    std::array<int, M> less{};
    long long result = 0;
    for (int i = n; i-- > 0;) {
        int x = id(i);
        result += less[x];
        record(i, x, less[x]);
        for (int j = 0; j < M; ++j) less[j] += x < j;
    }
    return result;
}

// 右から走査し、右側にある狭義に小さい要素の個数を記録する。
template<class Id, class Record>
long long count(int n, int m, Id id, Record record) {
    if (m <= 2) return count_small<2>(n, id, record);
    if (m <= 16) return count_small<16>(n, id, record);
    FenwickTree<int> freq(m);
    long long result = 0;
    for (int i = n; i-- > 0;) {
        int x = id(i), lower = freq.sum(x);
        result += lower;
        record(i, x, lower);
        freq.add(x, 1);
    }
    return result;
}

template<class Id>
long long count(int n, int m, Id id) {
    return count(n, m, id, [](int, int, int) {});
}

template<class T, class F>
auto with_ids(const std::vector<T>& a, F f) {
    if constexpr (std::is_integral_v<T> && sizeof(T) <= sizeof(unsigned long long)) {
        if (!a.empty()) {
            T lo = a[0], hi = a[0];
            for (T x : a) {
                if (x < lo) lo = x;
                if (hi < x) hi = x;
            }
            // 符号付きの両端を含む場合も差を符号なしで求める。
            using U = unsigned long long;
            U span = U(hi) - U(lo);
            if (span < a.size())
                return f(int(span) + 1, [&](int i) { return int(U(a[i]) - U(lo)); });
        }
    }
    auto ids = compress(a);
    int m = ids.empty() ? 0 : 1 + *std::max_element(ids.begin(), ids.end());
    return f(m, [&](int i) { return ids[i]; });
}

template<class Id>
std::vector<int> boundaries(int n, int m, Id id) {
    std::vector<int> end(std::size_t(m) + 1);
    for (int i = 0; i < n; ++i) ++end[id(i) + 1];
    for (int x = 0; x < m; ++x) end[x + 1] += end[x];
    return end;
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
    const int n = compression_detail::size_of(a.size());
    if constexpr (std::is_arithmetic_v<T>) {
        return inversion_detail::with_ids(a, [n](int m, auto id) {
            return inversion_detail::count(n, m, id);
        });
    } else {
        std::vector<int> order(n);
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
    InversionCounts result{std::vector<int>(n), std::vector<int>(n)};
    // 安定ソート後の順位は i - greater_left[i] + smaller_right[i]。
    if constexpr (std::is_arithmetic_v<T>) {
        result.total = inversion_detail::with_ids(a, [&](int m, auto id) {
            auto end = inversion_detail::boundaries(n, m, id);
            return inversion_detail::count(n, m, id, [&](int i, int x, int lower) {
                int rank = --end[x + 1];
                result.smaller_right[i] = lower;
                result.greater_left[i] = i - rank + lower;
            });
        });
    } else {
        std::vector<int> order(n);
        result.total = inversion_detail::merge_count(a, order, result.greater_left.data());
        for (int rank = 0; rank < n; ++rank) {
            int i = order[rank];
            result.smaller_right[i] = rank - i + result.greater_left[i];
        }
    }
    return result;
}

template<class T>
std::vector<long long> rotation_inversions(const std::vector<T>& a) {
    const int n = compression_detail::size_of(a.size());
    std::vector<long long> result(n);
    if constexpr (std::is_arithmetic_v<T>) {
        inversion_detail::with_ids(a, [&](int m, auto id) {
            auto end = inversion_detail::boundaries(n, m, id);
            long long inv = inversion_detail::count(n, m, id);
            for (int i = 0; i < n; ++i) {
                result[i] = inv;
                int x = id(i);
                inv += n - end[x + 1] - end[x];
            }
        });
    } else {
        std::vector<int> order(n);
        long long inv = inversion_detail::merge_count(a, order);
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
    }
    return result;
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
    return inversion_detail::count(n, n, [p = id.data()](int i) { return p[i]; });
}

#endif // Inversion_HPP
