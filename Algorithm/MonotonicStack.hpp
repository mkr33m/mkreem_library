#ifndef MonotonicStack_HPP
#define MonotonicStack_HPP

#include <cassert>
#include <functional>
#include <limits>
#include <utility>
#include <vector>

namespace monotonic_detail {
template<class A>
int length(const A& a) {
    assert(a.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
    return static_cast<int>(a.size());
}

// 左・右それぞれの隣接候補を独立に求める。見つからない場合は -1, n。
template<bool Left, class A, class Compare>
std::vector<int> nearest(const A& a, Compare better, bool strict) {
    const int n = length(a);
    std::vector<int> result(n);
    // 既に埋めた答えそのものをスタックのリンクに使う。
    int p = Left ? -1 : n;
    for (int j = 0; j < n; ++j) {
        int i = Left ? j : n - 1 - j;
        while (p != (Left ? -1 : n)
            && (strict ? !better(a[p], a[i]) : better(a[i], a[p]))) p = result[p];
        result[i] = p;
        p = i;
    }
    return result;
}

template<class A, class Compare, class Emit>
void contributions(const A& a, Compare better, bool leftmost, Emit emit) {
    int n = length(a);
    std::vector<int> stack;
    stack.reserve(n);
    for (int i = 0; i < n; ++i) {
        while (!stack.empty()) {
            int j = stack.back();
            // 同値の極値は左端か右端の一方だけに担当させる。
            if (leftmost ? !better(a[i], a[j]) : better(a[j], a[i])) break;
            stack.pop_back();
            int l = stack.empty() ? -1 : stack.back();
            emit(j, 1LL * (j - l) * (i - j));
        }
        stack.push_back(i);
    }
    while (!stack.empty()) {
        int j = stack.back();
        stack.pop_back();
        int l = stack.empty() ? -1 : stack.back();
        emit(j, 1LL * (j - l) * (n - j));
    }
}
} // namespace monotonic_detail

template<class A> std::vector<int> prev_smaller(const A& a, bool strict = true) {
    return monotonic_detail::nearest<true>(a, std::less<>{}, strict);
}
template<class A> std::vector<int> next_smaller(const A& a, bool strict = true) {
    return monotonic_detail::nearest<false>(a, std::less<>{}, strict);
}
template<class A> std::vector<int> prev_greater(const A& a, bool strict = true) {
    return monotonic_detail::nearest<true>(a, std::greater<>{}, strict);
}
template<class A> std::vector<int> next_greater(const A& a, bool strict = true) {
    return monotonic_detail::nearest<false>(a, std::greater<>{}, strict);
}

template<class A, class Compare>
std::vector<long long> subarray_extreme_counts(const A& a, Compare better, bool leftmost = true) {
    std::vector<long long> counts(a.size());
    monotonic_detail::contributions(a, better, leftmost,
        [&](int i, long long count) { counts[i] = count; });
    return counts;
}
template<class A> auto subarray_min_counts(const A& a, bool leftmost = true) {
    return subarray_extreme_counts(a, std::less<>{}, leftmost);
}
template<class A> auto subarray_max_counts(const A& a, bool leftmost = true) {
    return subarray_extreme_counts(a, std::greater<>{}, leftmost);
}

template<class Sum = long long, class A>
Sum subarray_min_sum(const A& a) {
    Sum result{};
    monotonic_detail::contributions(a, std::less<>{}, true,
        [&](int i, long long count) { result += Sum(a[i]) * Sum(count); });
    return result;
}
template<class Sum = long long, class A>
Sum subarray_max_sum(const A& a) {
    Sum result{};
    monotonic_detail::contributions(a, std::greater<>{}, true,
        [&](int i, long long count) { result += Sum(a[i]) * Sum(count); });
    return result;
}

#endif // MonotonicStack_HPP
