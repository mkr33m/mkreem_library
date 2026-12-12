#ifndef ternary_search_HPP
#define ternary_search_HPP

#include "detail/unimodal.hpp"

namespace search_detail {
// 内部では閉区間にして、右端が型の最大値でも r+1 を作らない。
template<class T, class F, class Order>
constexpr auto ternary_discrete(T l, T r, const F& f, const Order& order) {
    using U = std::make_unsigned_t<T>;
    if (l > r) throw std::invalid_argument("reversed optimization interval");
    while (U(U(r) - U(l)) >= 6) {
        T step = static_cast<T>(U(U(r) - U(l)) / 3);
        T a = l + step, b = r - step;
        if (order.left(evaluate(f, a), evaluate(f, b))) r = b - 1;
        else l = a + 1;
    }
    auto best = std::make_pair(l, evaluate(f, l));
    while (l < r) {
        ++l;
        auto y = evaluate(f, l);
        if (!order.left(best.second, y)) best = std::make_pair(l, std::move(y));
    }
    return best;
}
} // namespace search_detail

// 整数専用の API は半開区間 [l, r)。
template<bool get_min = true, class T, class F, class Compare = std::less<>>
[[nodiscard]] constexpr auto ternary_search_int(T l, T r, const F& f,
        SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    search_detail::width(l, r);
    return search_detail::ternary_discrete(l, T(r - 1), f, search_detail::Order<get_min, Compare>{tie, comp});
}

// 従来の関数名では、整数・実数ともに閉区間 [l, r]。
template<bool get_min = true, class F, class T, class Compare = std::less<>,
         std::enable_if_t<search_detail::integer<T>, int> = 0>
[[nodiscard]] constexpr auto ternary_search(T l, T r, const F& f,
        SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    return search_detail::ternary_discrete(l, r, f, search_detail::Order<get_min, Compare>{tie, comp});
}

template<bool get_min = true, class F, class T, class Compare = std::less<>,
         std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
[[nodiscard]] auto ternary_search(T l, T r, const F& f, int itr = 100,
        T abs_eps = 0, T rel_eps = 0, SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    search_detail::Order<get_min, Compare> order{tie, comp};
    search_detail::check_interval(l, r, itr, abs_eps, rel_eps);
    while (itr-- && !search_detail::close(l, r, abs_eps, rel_eps)) {
        T a = search_detail::interpolate(l, r, T(1) / 3);
        T b = search_detail::interpolate(l, r, T(2) / 3);
        if (!(l < a && a < b && b < r)) break;
        auto ya = search_detail::evaluate(f, a);
        auto yb = search_detail::evaluate(f, b);
        if (order.left(ya, yb)) r = b;
        else l = a;
    }
    return search_detail::finish(l, r, f, order);
}

#endif // ternary_search_HPP
