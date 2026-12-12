#ifndef SUBSET_CONVOLUTION_HPP
#define SUBSET_CONVOLUTION_HPP

#include "zeta_mobius.hpp"
#include <cstdint>
#include <limits>
#include <utility>

namespace zeta_detail {
inline size_t dimension(size_t size) {
    check_size(size);
    size_t n = 0;
    while (size > 1) {
        size /= 2;
        ++n;
    }
    return n;
}

inline size_t rank_of(size_t mask) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_popcountll(mask);
#else
    size_t rank = 0;
    for (; mask; mask &= mask - 1) ++rank;
    return rank;
#endif
}

// 積の第 k 行を作る。k の降順なら、左辺の第 k 行はこの後参照しない。
template <typename T>
void rank_product(const std::vector<std::vector<T>>& a, const std::vector<std::vector<T>>& b,
                  size_t k, std::vector<T>& row) {
    constexpr size_t block = 512;
    for (size_t start = 0; start < row.size(); start += block) {
        const size_t len = std::min(block, row.size() - start);
        if constexpr (is_mint<T>) {
            // 一度に足せる積の数を法から決める。途中の剰余も含めて 64 bit に収める。
            using U64 = std::uint64_t;
            constexpr U64 m = T::mod() - 1;
            constexpr U64 batch = (std::numeric_limits<U64>::max() - m) / (m ? m * m : 1);
            U64 sums[block] = {};
            for (size_t first = 0; first <= k;) {
                size_t end = first + std::min<U64>(batch, k + 1 - first);
                for (; first < end; ++first) {
                    const auto& x = a[first];
                    const auto& y = b[k - first];
                    for (size_t j = 0; j < len; ++j)
                        sums[j] += U64(x[start + j].val()) * y[start + j].val();
                }
                if (first <= k)
                    for (size_t j = 0; j < len; ++j) sums[j] %= T::mod();
            }
            for (size_t j = 0; j < len; ++j) row[start + j] = T::raw(sums[j] % T::mod());
        } else {
            std::fill_n(row.begin() + start, len, T(0));
            for (size_t i = 0; i <= k; ++i)
                for (size_t j = start; j < start + len; ++j)
                    row[j] = row[j] + a[i][j] * b[k - i][j];
        }
    }
}
} // namespace zeta_detail

// 行が要素数、列が集合。結果の [k][s] は s の大きさ k の部分集合上の総和。
template <typename T>
std::vector<std::vector<T>> ranked_zeta_transform(const std::vector<T>& f) {
    const auto n = zeta_detail::dimension(f.size());
    std::vector<std::vector<T>> rows(n + 1);
    for (auto& row : rows) row.resize(f.size(), T(0));
    for (std::size_t s = 0; s < f.size(); ++s) rows[zeta_detail::rank_of(s)][s] = f[s];
    for (auto& row : rows) subset_zeta_transform(row);
    return rows;
}

// 各行を逆変換し、列 s には次数 |s| の係数だけを取り出す。
template <typename T>
std::vector<T> ranked_mobius_transform(std::vector<std::vector<T>> rows) {
    if (rows.empty() || rows.size() != zeta_detail::dimension(rows[0].size()) + 1)
        throw std::invalid_argument("wrong number of ranks");
    for (auto& row : rows) {
        if (row.size() != rows[0].size()) throw std::invalid_argument("different rank lengths");
        subset_mobius_transform(row);
    }
    std::vector<T> result(rows[0].size(), T(0));
    for (std::size_t s = 0; s < result.size(); ++s) result[s] = rows[zeta_detail::rank_of(s)][s];
    return result;
}

template <typename T>
std::vector<T> subset_convolution(const std::vector<T>& a, const std::vector<T>& b) {
    if (a.size() != b.size()) throw std::invalid_argument("different lengths");
    auto x = ranked_zeta_transform(a);
    auto y = ranked_zeta_transform(b);
    std::vector<T> row(a.size(), T(0));
    for (std::size_t k = x.size(); k-- > 0;) {
        zeta_detail::rank_product(x, y, k, row);
        row.swap(x[k]);
        y.pop_back();
    }
    return ranked_mobius_transform(std::move(x));
}

#endif // SUBSET_CONVOLUTION_HPP
