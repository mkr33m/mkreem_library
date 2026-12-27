#ifndef MKREEM_TWO_POINTERS_HPP
#define MKREEM_TWO_POINTERS_HPP

#include "Compression.hpp"
#include <cassert>
#include <limits>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace two_pointers_detail {
// [l, r) の中身だけを利用者の状態に残す。円環も右端は折り返さずに表す。
template<bool Minimum, bool Circular, class Test, class Add, class Remove, class Visit>
void scan(int n, Test& test, Add& add, Remove& remove, Visit& visit) {
    assert(n >= 0 && (!Circular || n <= std::numeric_limits<int>::max() / 2 + 1));
    auto index = [n](int i) { return Circular && i >= n ? i - n : i; };
    int r = 0;
    for (int l = 0; l < n; ++l) {
        const int end = Circular ? l + n : n;
        if constexpr (Minimum) {
            // 空区間は調べない。単体で条件を満たす場合も必ず 1 要素は追加する。
            if (r == l) add(index(r++));
            int answer = -1;
            while (true) {
                if (test()) {
                    answer = r;
                    break;
                }
                if (r == end) break;
                add(index(r++));
            }
            visit(l, answer);
            remove(l);
        } else {
            while (r < end && test(index(r))) add(index(r++));
            visit(l, r);
            if (r == l) ++r; // 追加しなかった要素は削除もしない。
            else remove(l);
        }
    }
    if constexpr (Circular) {
        for (int i = n; i < r; ++i) remove(i - n);
    }
}

template<bool Minimum, class Test, class Add, class Remove, class Visit>
void run(int n, Test& test, Add& add, Remove& remove, bool circular, Visit&& visit) {
    if (circular) scan<Minimum, true>(n, test, add, remove, visit);
    else scan<Minimum, false>(n, test, add, remove, visit);
}

template<bool Minimum>
struct Best {
    std::pair<int, int> range{-1, -1};
    void operator()(int l, int r) {
        int len = range.second - range.first;
        if (r > l && (Minimum ? !len || r - l < len : r - l > len)) range = {l, r};
    }
};

// 右端 r で初めて条件を破るすべての左端をまとめて確定する。
template<bool Distinct, class Key>
std::vector<int> by_value(int n, int k, int alphabet, Key key) {
    std::vector<int> right(n, n);
    if (!Distinct && k >= alphabet) return right;
    std::vector<int> state(alphabet, Distinct ? -1 : 0);
    int l = 0;
    for (int r = 0; r < n; ++r) {
        int& x = state[key(r)];
        if constexpr (Distinct) {
            // x は直前の出現位置。範囲の先頭から x までが一度に確定する。
            while (l <= x) right[l++] = r;
            x = r;
        } else if (x++ == 0 && --k < 0) {
            do {
                right[l] = r;
            } while (--state[key(l++)] != 0);
            ++k;
        }
    }
    return right;
}

template<bool Distinct, class Sequence>
std::vector<int> grouped(const Sequence& a, int k) {
    assert(k >= 0);
    if constexpr (std::is_convertible_v<const Sequence&, std::string_view>) {
        std::string_view s(a);
        return by_value<Distinct>(compression_detail::size_of(s.size()), k, 256,
            [&](int i) { return static_cast<unsigned char>(s[i]); });
    } else {
        int n = compression_detail::size_of(a.size());
        if (!Distinct && k >= n) return std::vector<int>(n, n);
        auto id = compress(a);
        return by_value<Distinct>(n, k, n, [&](int i) { return id[i]; });
    }
}
} // namespace two_pointers_detail

// 条件が部分区間にも引き継がれるとき、各 l で [l, r) を作れる最大 r。
// can_add(i) は i を右に足してよいかを状態を変えず判定する。単体も不可なら r=l。
// add(i), remove(i) は右端に追加、左端から削除。空の状態で始め、空に戻す。
// 円環は長さ n まで。2n-1 が int に収まること。渡す添字は [0,n)、右端は l+n 以下。
// コールバックの呼び出しは合計 O(n) 回。右端列以外の追加領域は O(1)。
template<class CanAdd, class Add, class Remove>
std::vector<int> max_right_all(int n, CanAdd&& can_add, Add&& add, Remove&& remove,
                               bool circular = false) {
    assert(n >= 0);
    std::vector<int> right(n);
    two_pointers_detail::run<false>(n, can_add, add, remove, circular,
        [&](int l, int r) { right[l] = r; });
    return right;
}

// 条件が区間を広げても保たれるとき、各 l で ok() を満たす最小の r>l。なければ -1。
// ok() は現在の非空区間を調べるだけで状態を変更しない。
template<class Ok, class Add, class Remove>
std::vector<int> min_right_all(int n, Ok&& ok, Add&& add, Remove&& remove,
                               bool circular = false) {
    assert(n >= 0);
    std::vector<int> right(n);
    two_pointers_detail::run<true>(n, ok, add, remove, circular,
        [&](int l, int r) { right[l] = r; });
    return right;
}

// max_right_all と同じ条件を満たす非空区間数。円環は開始位置別に数える。
template<class CanAdd, class Add, class Remove>
long long count_subarrays(int n, CanAdd&& can_add, Add&& add, Remove&& remove,
                          bool circular = false) {
    long long count = 0;
    two_pointers_detail::run<false>(n, can_add, add, remove, circular,
        [&](int l, int r) { count += r - l; });
    return count;
}

// 最長は max_right_all、最短は min_right_all と同じ条件。左端が最小の解を選ぶ。
// 答えは半開区間 {l, r}。非空の解がなければ {-1, -1}。
template<class CanAdd, class Add, class Remove>
std::pair<int, int> longest_subarray(int n, CanAdd&& can_add, Add&& add, Remove&& remove,
                                    bool circular = false) {
    two_pointers_detail::Best<false> best;
    two_pointers_detail::run<false>(n, can_add, add, remove, circular, best);
    return best.range;
}

template<class Ok, class Add, class Remove>
std::pair<int, int> shortest_subarray(int n, Ok&& ok, Add&& add, Remove&& remove,
                                     bool circular = false) {
    two_pointers_detail::Best<true> best;
    two_pointers_detail::run<true>(n, ok, add, remove, circular, best);
    return best.range;
}

// 文字列はバイト単位。vector<T> は座標圧縮してから O(n) で走査する。
template<class Sequence>
std::vector<int> max_right_at_most_k(const Sequence& a, int k) {
    return two_pointers_detail::grouped<false>(a, k);
}

template<class Sequence>
std::vector<int> max_right_distinct(const Sequence& a) {
    return two_pointers_detail::grouped<true>(a, 0);
}

// 最大右端列が既にある場合の集計。min_right_all の結果には使わない。
inline long long count_subarrays(const std::vector<int>& right) {
    long long count = 0;
    int l = 0;
    for (int r : right) count += r - l++;
    return count;
}

inline std::pair<int, int> longest_subarray(const std::vector<int>& right) {
    two_pointers_detail::Best<false> best;
    int l = 0;
    for (int r : right) best(l++, r);
    return best.range;
}

// 最小右端列 (min_right_all の結果) から最短区間を求める。
inline std::pair<int, int> shortest_subarray(const std::vector<int>& right) {
    two_pointers_detail::Best<true> best;
    int l = 0;
    for (int r : right) best(l++, r);
    return best.range;
}

#endif // MKREEM_TWO_POINTERS_HPP
