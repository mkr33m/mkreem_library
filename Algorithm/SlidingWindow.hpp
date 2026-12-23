#ifndef SlidingWindow_HPP
#define SlidingWindow_HPP

#include <algorithm>
#include <cassert>
#include <functional>
#include <limits>
#include <type_traits>
#include <vector>

namespace sliding_window_detail {
// 候補を連続配置し、末尾まで使い切ったときだけ先頭へ詰める。
template<bool Index, class A, class Compare>
auto slide(const A& a, int k, Compare better, bool leftmost) {
    using T = std::conditional_t<Index, int, typename A::value_type>;
    std::vector<T> result;
    assert(k > 0 && a.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
    int n = static_cast<int>(a.size());
    if (k > n) return result;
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
