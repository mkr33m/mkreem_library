#ifndef Manacher_HPP
#define Manacher_HPP

#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>
#include "detail/sequence_view.hpp"

// odd[i] は中心 i を含む片側の長さ。even[i] は i-1 と i の間を中心とする片側の長さ。
class Manacher {
    template<int Gap, class S>
    static void scan(const S& s, int n, std::vector<int>& rad) {
        rad.assign(std::size_t(n) + Gap, 0);
        // [l,r) は既知の回文のうち最も右に達しているもの。
        for (int i = 0, l = 0, r = 0; i < n; ++i) {
            int k = i < r ? std::min(rad[l + (r - i) - 1 + Gap], r - i) : 1 - Gap;
            while (k + Gap <= i && k < n - i && s[i - k - Gap] == s[i + k]) ++k;
            rad[i] = k;
            if (i + k > r) {
                l = i - k + 1 - Gap;
                r = i + k;
            }
        }
    }

public:
    std::vector<int> odd, even;
    Manacher() : even(1, 0) {}
    template<class S>
    explicit Manacher(const S& s) { build(s); }
    template<class S>
    void build(const S& s) {
        const auto& a = mkreem_sequence_detail::view(s);
        const int n = mkreem_sequence_detail::length(a);
        scan<0>(a, n, odd);
        scan<1>(a, n, even);
    }

    int size() const { return int(odd.size()); }
    bool is_palindrome(int l, int r) const {
        assert(0 <= l && l <= r && r <= size());
        const int h = (r - l) / 2;
        return (r - l) % 2 ? odd[l + h] > h : even[l + h] >= h;
    }

    // 出現ごとに数える。空区間は除く。
    long long count() const {
        long long ans = 0;
        for (int x : odd) ans += x;
        for (int x : even) ans += x;
        return ans;
    }
    // 最長回文の半開区間。複数あれば最も左。
    std::pair<int, int> longest() const {
        int l = 0, len = 0;
        for (int i = 0; i < size(); ++i) {
            if (2 * even[i] > len) {
                l = i - even[i];
                len = 2 * even[i];
            }
            if (2 * odd[i] - 1 > len) {
                l = i - odd[i] + 1;
                len = 2 * odd[i] - 1;
            }
        }
        return {l, l + len};
    }
    // Library Checker の Enumerate Palindromes 形式。
    std::vector<int> lengths() const {
        std::vector<int> a(odd.empty() ? 0 : 2 * odd.size() - 1);
        for (std::size_t i = 0; i < odd.size(); ++i) {
            a[2 * i] = 2 * odd[i] - 1;
            if (i) a[2 * i - 1] = 2 * even[i];
        }
        return a;
    }
};

template<class S>
std::vector<int> manacher(const S& s) {
    return Manacher(s).lengths();
}

#endif // Manacher_HPP
