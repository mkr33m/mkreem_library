#ifndef SlidingWindow_HPP
#define SlidingWindow_HPP

#include <algorithm>
#include <cassert>
#include <functional>
#include <limits>
#include <type_traits>
#include <vector>

namespace sliding_window_detail {
// 整数の添字版。各窓をブロックの suffix と次のブロックの prefix に分ける。
template<bool Leftmost, class A, class Compare>
std::vector<int> slide_indices(const A& a, int n, int k, Compare better) {
    using V = typename A::value_type;
    std::vector<int> result(n - k + 1);
    auto prefer_left = [&](V x, V y) {
        return Leftmost ? !better(y, x) : better(x, y);
    };
    for (int l = 0; l <= n - k; l += k) {
        const int r = l + k;
        const int last = std::min(r - 1, n - k);
        int pos = r - 1;
        V best = a[pos];
        auto prepend = [&](int j) {
            const V x = a[j];
            if (prefer_left(x, best)) {
                best = x;
                pos = j;
            }
        };
        // 窓の始点になれる位置だけ、suffix の答えを結果領域に仮置きする。
        for (int i = r - 1; i > last; --i) prepend(i - 1);
        result[last] = pos;
        for (int i = last; i > l; --i) {
            prepend(i - 1);
            result[i - 1] = pos;
        }
        if (last == l) break;
        pos = r;
        best = a[r];
        for (int i = l + 1; ; ++i) {
            const int left = result[i];
            result[i] = prefer_left(a[left], best) ? left : pos;
            if (i == last) break;
            const V x = a[i + k];
            if (!prefer_left(best, x)) {
                best = x;
                pos = i + k;
            }
        }
    }
    return result;
}

template<bool Index, class A, class Compare>
auto slide(const A& a, int k, Compare better, bool leftmost) {
    using T = std::conditional_t<Index, int, typename A::value_type>;
    std::vector<T> result;
    assert(k > 0 && a.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
    int n = static_cast<int>(a.size());
    if (k > n) return result;
    if constexpr (Index) {
        if (k == 1) {
            result.resize(n);
            for (int i = 0; i < n; ++i) result[i] = i;
            return result;
        }
        // NaN やプロキシの比較順を変えないよう、整数を直接読める場合に限る。
        using V = typename A::value_type;
        if constexpr (std::is_integral_v<V> && !std::is_same_v<V, bool> &&
                      std::is_same_v<V, std::decay_t<decltype(a[k])>>) {
            if (leftmost) return slide_indices<true>(a, n, k, better);
            return slide_indices<false>(a, n, k, better);
        }
    }
    result.reserve(n - k + 1);
    // 値だけなら長さ k のブロックの suffix / prefix を使う。
    // 連続アクセスだけになり、候補を取り除くループの分岐もなくなる。
    if constexpr (!Index && std::is_arithmetic_v<T> && !std::is_same_v<T, bool>) {
        if (k == 1) { result.assign(a.begin(), a.end()); return result; }
        std::vector<T> suffix(k);
        auto best = [&](T x, T y) { return better(x, y) ? x : y; };
        for (int l = 0; l <= n - k; l += k) {
            int r = l + k;
            T v = a[r - 1];
            suffix[k - 1] = v;
            for (int j = k - 1; j > 0; --j) {
                v = best(v, a[l + j - 1]);
                suffix[j - 1] = v;
            }
            result.push_back(v);
            const int extra = std::min(k - 1, n - r);
            if (!extra) break;
            v = a[r];
            for (int j = 1; j <= extra; ++j) {
                v = best(v, a[r + j - 1]);
                result.push_back(best(suffix[j], v));
            }
        }
        return result;
    }
    // 候補を連続配置し、末尾まで使い切ったときだけ先頭へ詰める。
    const int cap = k > n / 2 ? n : k * 2;
    std::vector<int> q(cap);
    int head = 0, tail = 0;
    for (int i = 0; i < n; ++i) {
        if (head < tail && q[head] <= i - k) ++head;
        while (head < tail) {
            int last = q[tail - 1];
            if (leftmost ? !better(a[i], a[last]) : better(a[last], a[i])) break;
            --tail;
        }
        if (tail == cap) {
            std::copy(q.begin() + head, q.end(), q.begin());
            tail -= head;
            head = 0;
        }
        q[tail++] = i;
        if (i >= k - 1) {
            if constexpr (Index) result.push_back(q[head]);
            else result.push_back(a[q[head]]);
        }
    }
    return result;
}
} // namespace sliding_window_detail

template<class A> auto sliding_argmin(const A& a, int k, bool leftmost = true) {
    return sliding_window_detail::slide<true>(a, k, std::less<>{}, leftmost);
}
template<class A> auto sliding_argmax(const A& a, int k, bool leftmost = true) {
    return sliding_window_detail::slide<true>(a, k, std::greater<>{}, leftmost);
}
template<class A> auto sliding_min(const A& a, int k) {
    return sliding_window_detail::slide<false>(a, k, std::less<>{}, true);
}
template<class A> auto sliding_max(const A& a, int k) {
    return sliding_window_detail::slide<false>(a, k, std::greater<>{}, true);
}

#endif // SlidingWindow_HPP
