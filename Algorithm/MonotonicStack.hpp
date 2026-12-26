#ifndef MonotonicStack_HPP
#define MonotonicStack_HPP

#include <cassert>
#include <functional>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

namespace monotonic_detail {
// 最終結果が Sum に収まっても各項の積がはみ出すことがある。
template<class Sum>
using Accumulator = std::conditional_t<std::is_integral_v<Sum> &&
    std::is_signed_v<Sum> && sizeof(Sum) <= 8, __int128, Sum>;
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
    if (n == 0) return result;
    const int none = Left ? -1 : n;
    int p = none;
    result[Left ? 0 : n - 1] = none;
    for (int j = 1; j < n; ++j) {
        const int i = Left ? j : n - 1 - j;
        const int adjacent = Left ? i - 1 : i + 1;
        auto discard = [&](int k) {
            return strict ? !better(a[k], a[i]) : better(a[i], a[k]);
        };
        // p は隣の要素の答え。隣を飛ばすときに result[adjacent] を読み直さずに済む。
        if (discard(adjacent)) {
            while (p != none && discard(p)) p = result[p];
        } else {
            p = adjacent;
        }
        result[i] = p;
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
    using Acc = monotonic_detail::Accumulator<Sum>;
    Acc result{};
    monotonic_detail::contributions(a, std::less<>{}, true,
        [&](int i, long long count) { result += Acc(a[i]) * Acc(count); });
    return Sum(result);
}
template<class Sum = long long, class A>
Sum subarray_max_sum(const A& a) {
    using Acc = monotonic_detail::Accumulator<Sum>;
    Acc result{};
    monotonic_detail::contributions(a, std::greater<>{}, true,
        [&](int i, long long count) { result += Acc(a[i]) * Acc(count); });
    return Sum(result);
}

#endif // MonotonicStack_HPP
