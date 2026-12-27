#ifndef MKREEM_PERMUTATION_HPP
#define MKREEM_PERMUTATION_HPP

#include "Compression.hpp"
#include <functional>

inline bool is_permutation_0based(const std::vector<int>& p) {
    int n = compression_detail::size_of(p.size());
    std::vector<unsigned char> seen(n);
    for (int i : p) {
        if (i < 0 || i >= n || seen[i]) return false;
        seen[i] = 1;
    }
    return true;
}

template<class Sequence, class Compare = std::less<>>
std::vector<int> sort_indices(const Sequence& a, Compare comp = {}) {
    std::vector<int> p(compression_detail::size_of(a.size()));
    std::iota(p.begin(), p.end(), 0);
    std::sort(p.begin(), p.end(), [&](int i, int j) { return comp(a[i], a[j]); });
    return p;
}

template<class Sequence, class Compare = std::less<>>
std::vector<int> stable_sort_indices(const Sequence& a, Compare comp = {}) {
    std::vector<int> p(compression_detail::size_of(a.size()));
    std::iota(p.begin(), p.end(), 0);
    std::stable_sort(p.begin(), p.end(), [&](int i, int j) { return comp(a[i], a[j]); });
    return p;
}

inline std::vector<int> inverse_permutation(const std::vector<int>& p) {
    int n = compression_detail::size_of(p.size());
    std::vector<int> q(n, -1);
    for (int i = 0; i < n; ++i) {
        assert(0 <= p[i] && p[i] < n && q[p[i]] == -1);
        q[p[i]] = i;
    }
    return q;
}

// 新しい位置 i に元の位置 p[i] を置く。
template<class Sequence>
Sequence apply_permutation(const Sequence& a, const std::vector<int>& p) {
    assert(p.size() == a.size() && is_permutation_0based(p));
    Sequence result;
    result.reserve(p.size());
    for (int i : p) result.push_back(a[i]);
    return result;
}

// 全ての列に同じ順列を適用。列は互いにも p とも別のオブジェクトを渡す。
template<class... Sequences>
void reorder_by(const std::vector<int>& p, Sequences&... cols) {
    ((cols = apply_permutation(cols, p)), ...);
}

inline std::vector<int> compose_permutations(const std::vector<int>& p, const std::vector<int>& q) {
    assert(is_permutation_0based(p));
    return apply_permutation(p, q); // p[q[i]]
}

namespace permutation_detail {
// 全サイクルで一時領域を共有。固定点が多いときも個別の確保は不要。
template<class Visit>
void for_cycles(const std::vector<int>& p, Visit visit) {
    int n = compression_detail::size_of(p.size());
    std::vector<unsigned char> seen(n);
    std::vector<int> cycle;
    for (int i = 0; i < n; ++i) if (!seen[i]) {
        cycle.clear();
        int j = i;
        do {
            assert(0 <= j && j < n && !seen[j]);
            seen[j] = 1;
            cycle.push_back(j);
            j = p[j];
        } while (j != i);
        visit(cycle);
    }
}
} // namespace permutation_detail

inline std::vector<std::vector<int>> permutation_cycles(const std::vector<int>& p) {
    std::vector<std::vector<int>> result;
    permutation_detail::for_cycles(p, [&](const auto& c) { result.push_back(c); });
    return result;
}

inline std::vector<int> permutation_power(const std::vector<int>& p, long long k) {
    std::vector<int> q(p.size());
    permutation_detail::for_cycles(p, [&](const auto& c) {
        const int len = int(c.size());
        int j = int(k % len);
        if (j < 0) j += len;
        for (int x : c) {
            q[x] = c[j];
            if (++j == len) j = 0;
        }
    });
    return q;
}

inline int min_permutation_swaps(const std::vector<int>& p) {
    int answer = 0;
    permutation_detail::for_cycles(p, [&](const auto& c) { answer += int(c.size()) - 1; });
    return answer;
}

inline int min_permutation_swaps(const std::vector<int>& from, const std::vector<int>& to) {
    return min_permutation_swaps(compose_permutations(inverse_permutation(from), to));
}

// 同値を元の順に並べた 0..n-1 の順位。同順位を与える場合は compress を使う。
template<class Sequence, class Compare = std::less<>>
std::vector<int> stable_ranks(const Sequence& a, Compare comp = {}) {
    return inverse_permutation(stable_sort_indices(a, comp));
}

#endif // MKREEM_PERMUTATION_HPP
