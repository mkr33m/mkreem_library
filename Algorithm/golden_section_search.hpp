#ifndef golden_section_search_HPP
#define golden_section_search_HPP

#include "detail/unimodal.hpp"

// [l, r] を黄金比で分割し、残した内点の評価値を次の反復に引き継ぐ。
template<bool get_min = true, class T, class F, class Compare = std::less<>>
[[nodiscard]] auto golden_section_search(T l, T r, const F& f, int itr = 100,
        T abs_eps = 0, T rel_eps = 0, SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    search_detail::check_interval(l, r, itr, abs_eps, rel_eps);
    search_detail::Order<get_min, Compare> order{tie, comp};
    constexpr T ratio = T(0.61803398874989484820458683436563811772L);
    T a = search_detail::interpolate(l, r, 1 - ratio);
    T b = search_detail::interpolate(l, r, ratio);
    if (itr == 0 || search_detail::close(l, r, abs_eps, rel_eps) || !(l < a && a < b && b < r))
        return search_detail::finish(l, r, f, order);

    auto left = std::make_pair(a, search_detail::evaluate(f, a));
    auto right = std::make_pair(b, search_detail::evaluate(f, b));
    for (;;) {
        bool keep_left = order.left(left.second, right.second);
        if (keep_left) r = right.first;
        else l = left.first;
        const auto& kept = keep_left ? left : right;
        if (--itr == 0 || search_detail::close(l, r, abs_eps, rel_eps))
            return search_detail::finish(l, r, f, order, kept);

        T x = search_detail::interpolate(l, r, keep_left ? 1 - ratio : ratio);
        if (keep_left ? !(l < x && x < kept.first) : !(kept.first < x && x < r))
            return search_detail::finish(l, r, f, order, kept);
        auto next = std::make_pair(x, search_detail::evaluate(f, x));
        if (keep_left) {
            right = std::move(left);
            left = std::move(next);
        } else {
            left = std::move(right);
            right = std::move(next);
        }
    }
}

#endif // golden_section_search_HPP
