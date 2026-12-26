#ifndef GeneralizedSuffixArray_HPP
#define GeneralizedSuffixArray_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <deque>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "./SuffixArray.hpp"

namespace internal_suffix_array {

// 番兵の接尾辞を飛ばし、2 列の境界をまたぐ隣接対だけを調べる。
// second は連結列での 2 列目の先頭位置。
inline std::tuple<int, int, int> longest_common_pair(const std::vector<int>& sa,
                                                   const std::vector<int>& lcp, int skip, int second) {
    int x = 0, y = 0, best = 0;
    for (int k = skip; k < static_cast<int>(lcp.size()); ++k) {
        if (lcp[k] <= best) continue;
        int i = sa[k], j = sa[k + 1];
        if ((i < second) == (j < second)) continue;
        if (i > j) std::swap(i, j);
        x = i;
        y = j - second;
        best = lcp[k];
    }
    return {x, y, best};
}

} // namespace internal_suffix_array

class GeneralizedSuffixArray {
    using Index = SuffixArray<std::vector<int>>;
    std::vector<int> offset_, owner_;
    Index index_;

    static Index build_index(const std::vector<std::string>& strings, std::vector<int>& offset) {
        constexpr std::size_t limit = std::numeric_limits<int>::max() - 1;
        if (strings.size() > limit - 255)
            throw std::length_error("GeneralizedSuffixArray: too many strings");
        std::size_t n = strings.size();
        for (const auto& s : strings) {
            if (s.size() > limit - n)
                throw std::length_error("GeneralizedSuffixArray: input too large");
            n += s.size();
        }

        // 番兵は文字より小さく、列ごとに異なる。同じ接尾辞は列番号順に並ぶ。
        const int k = static_cast<int>(strings.size());
        std::vector<int> joined;
        joined.reserve(n);
        offset.reserve(k + 1);
        for (int a = 0; a < k; ++a) {
            offset.push_back(static_cast<int>(joined.size()));
            for (unsigned char c : strings[a]) joined.push_back(k + c);
            joined.push_back(a);
        }
        offset.push_back(static_cast<int>(n));
        return Index(std::move(joined), k + 255);
    }

    int position(int a, int i) const {
        assert(0 <= i && i <= length(a));
        return offset_[a] + i;
    }

public:
    explicit GeneralizedSuffixArray(const std::vector<std::string>& strings)
        : index_(build_index(strings, offset_)) {
        // SA 構築中の作業領域を解放した後に、各位置の列番号を保存する。
        owner_.reserve(offset_.back());
        for (int a = 0; a < string_count(); ++a)
            owner_.insert(owner_.end(), offset_[a + 1] - offset_[a], a);
    }

    int string_count() const { return static_cast<int>(offset_.size()) - 1; }
    int size() const { return offset_.back() - string_count(); }
    int length(int a) const {
        assert(0 <= a && a < string_count());
        return offset_[a + 1] - offset_[a] - 1;
    }

    // 番兵から始まる先頭 string_count() 個を除いた非空接尾辞の順位を使う。
    std::pair<int, int> operator[](int k) const {
        assert(0 <= k && k < size());
        const int p = index_.sa[k + string_count()];
        const int a = owner_[p];
        return {a, p - offset_[a]};
    }
    int rank(int a, int i) const {
        assert(0 <= i && i < length(a));
        return index_.rank[offset_[a] + i] - string_count();
    }
    int adjacent_lcp(int k) const {
        assert(0 <= k && k < size() - 1);
        return index_.lcp_array[k + string_count()];
    }

    int lcp(int a, int i, int b, int j) const {
        const int p = position(a, i), q = position(b, j);
        if (p == q) return length(a) - i;
        if (i == length(a) || j == length(b)) return 0;
        return index_.lcp(p, q);
    }
    int compare(int a, int l, int r, int b, int s, int t) const {
        assert(l <= r && s <= t);
        return index_.compare(position(a, l), position(a, r), position(b, s), position(b, t));
    }
    bool equal(int a, int l, int r, int b, int s, int t) const {
        assert(0 <= l && l <= r && r <= length(a));
        assert(0 <= s && s <= t && t <= length(b));
        return r - l == t - s && (l == r || lcp(a, l, b, s) >= r - l);
    }

    // 全列に共通する最長の部分文字列。長さが同じなら辞書順最小を選ぶ。
    // 戻り値は {各列での開始位置, 長さ}。出現位置は任意の 1 箇所。
    std::pair<std::vector<int>, int> longest_common_substring() const {
        const int count = string_count(), n = size();
        std::vector<int> starts(count, 0);
        if (count <= 1) return {std::move(starts), n};
        for (int a = 0; a < count; ++a)
            if (length(a) == 0) return {std::move(starts), 0};
        if (count == 2) {
            const auto [x, y, len] = internal_suffix_array::longest_common_pair(
                index_.sa, index_.lcp_array, count, offset_[1]);
            starts[0] = x;
            starts[1] = y;
            return {std::move(starts), len};
        }

        // starts を各列の最終出現順位に使う。既知の最長値以下の LCP を
        // またぐ区間は改善しないので、左端を飛ばして列数だけリセットする。
        std::fill(starts.begin(), starts.end(), -1);
        auto owner = [&](int k) { return owner_[index_.sa[count + k]]; };
        std::deque<int> minima;
        int left = 0, covered = 0, next = 0, best = 0, first = 0, last = -1;
        for (int right = 0; right < n; ++right) {
            if (right > 0 && adjacent_lcp(right - 1) <= best) {
                left = right;
                covered = 0;
            }
            const int a = owner(right);
            if (starts[a] < left) ++covered;
            starts[a] = right;
            if (covered < count) continue;

            // 右端が同じなら全列を含む最短の区間だけでよい。
            // [left, right) の隣接 LCP の最小値を求める。next は戻らない。
            while (starts[owner(left)] > left) ++left;
            while (!minima.empty() && minima.front() < left) minima.pop_front();
            for (next = std::max(next, left); next < right; ++next) {
                const int h = adjacent_lcp(next);
                while (!minima.empty() && adjacent_lcp(minima.back()) >= h)
                    minima.pop_back();
                minima.push_back(next);
            }
            const int h = adjacent_lcp(minima.front());
            if (h > best) {
                best = h;
                first = left;
                last = right;
            }
            // 左端はその列の最後の出現なので、外すとちょうど 1 列欠ける。
            ++left;
            --covered;
        }
        if (!best) std::fill(starts.begin(), starts.end(), 0);
        for (int k = first; k <= last; ++k) {
            auto [a, i] = (*this)[k];
            starts[a] = i;
        }
        return {std::move(starts), best};
    }
};

// 2 列だけなら、異なる列に由来する隣接接尾辞を調べればよい。
// 戻り値は {s での開始位置, t での開始位置, 長さ}。同長なら辞書順最小。
inline std::tuple<int, int, int> longest_common_substring(std::string_view s, std::string_view t) {
    if (s.empty() || t.empty()) return {0, 0, 0};
    constexpr std::size_t limit = std::numeric_limits<int>::max() - 2;
    if (s.size() > limit || t.size() > limit - s.size())
        throw std::length_error("longest_common_substring: input too large");
    const int split = static_cast<int>(s.size());
    std::vector<int> joined;
    joined.reserve(s.size() + 1 + t.size());
    for (unsigned char c : s) joined.push_back(c + 1);
    joined.push_back(0);
    for (unsigned char c : t) joined.push_back(c + 1);

    const auto sa = suffix_array(joined, 256);
    const auto lcp = lcp_array(joined, sa);
    return internal_suffix_array::longest_common_pair(sa, lcp, 1, split + 1);
}

#endif // GeneralizedSuffixArray_HPP
