#ifndef exponential_search_HPP
#define exponential_search_HPP

#include "bisect.hpp"

namespace search_detail {
// start から右に進む。最後の 2 点は差が T に収まらなくても比較できる。
template<class T, class F>
std::optional<std::pair<T, T>> expand(T start, const F& f, bool initial, T step) {
    constexpr T limit = std::numeric_limits<T>::max();
    T prev = start;
    bool last = false;
    while (prev < limit) {
        T next = last || start >= limit - step ? limit : T(start + step);
        if constexpr (std::is_floating_point_v<T>) {
            if (next <= prev) {
                next = std::nextafter(prev, limit);
                step = next - start;
            }
        }
        if (bool(f(next)) != initial) {
            if (initial) return std::pair<T, T>{prev, next};
            return std::pair<T, T>{next, prev};
        }
        prev = next;
        last = step > limit / 2;
        if (!last) step *= 2;
    }
    return std::nullopt;
}
} // namespace search_detail

// 変化があれば (真側, 偽側) を返す。整数・実数の両方で使用可能。
template<class T, class F>
[[nodiscard]] std::optional<std::pair<T, T>>
exponential_search_bounds(T start, const F& f, T step = 1) {
    static_assert(search_detail::integer<T> || std::is_floating_point_v<T>);
    if (!search_detail::finite(start) || !search_detail::finite(step) || step <= 0)
        throw std::invalid_argument("invalid exponential search start or step");
    return search_detail::expand(start, f, bool(f(start)), step);
}

// f(start) と異なる値を初めて取る位置。
template<class T, class F>
[[nodiscard]] std::optional<T> exponential_search(T start, const F& f) {
    static_assert(search_detail::integer<T>);
    auto bounds = exponential_search_bounds(start, f);
    if (!bounds) return std::nullopt;
    auto [ok, ng] = *bounds;
    bisect(ok, ng, f);
    return ok > ng ? ok : ng;
}

template<class T, class F>
[[nodiscard]] std::optional<T> exponential_search_real(T start, const F& f, T step = 1,
                                                      int itr = 80, T abs_eps = 0, T rel_eps = 0) {
    search_detail::check_real(start, start, itr, abs_eps, rel_eps);
    auto bounds = exponential_search_bounds(start, f, step);
    if (!bounds) return std::nullopt;
    auto [ok, ng] = *bounds;
    search_detail::bisect_real_impl(ok, ng, f, itr, abs_eps, rel_eps);
    return ok > ng ? ok : ng;
}

template<class T, class F>
[[nodiscard]] std::optional<T> unbounded_first_true(T start, const F& f) {
    static_assert(search_detail::integer<T>);
    if (f(start)) return start;
    auto bounds = search_detail::expand(start, f, false, T(1));
    if (!bounds) return std::nullopt;
    return bisect(bounds->first, bounds->second, f);
}

template<class T, class F>
[[nodiscard]] std::optional<T> unbounded_last_true(T start, const F& f) {
    static_assert(search_detail::integer<T>);
    if (!f(start)) return std::nullopt;
    auto bounds = search_detail::expand(start, f, true, T(1));
    if (!bounds) return std::numeric_limits<T>::max();
    return bisect(bounds->first, bounds->second, f);
}

#endif // exponential_search_HPP
