#ifndef unimodal_search_HPP
#define unimodal_search_HPP

#include "golden_section_search.hpp"

namespace search_detail {
// 最適区間の外では狭義単調。隣接比較の結果が切り替わる位置を探す。
template<bool get_min, class T, class F, class Compare>
constexpr T optimum(T l, T r, const F& f, SearchTie tie, const Compare& comp) {
    width(l, r);
    Order<get_min, Compare> order{tie, comp};
    return search_detail::partition(l, T(r - 1), [&](T x) {
        return !order.left(evaluate(f, x), evaluate(f, T(x + 1)));
    });
}
} // namespace search_detail

template<bool get_min = true, class T, class F, class Compare = std::less<>>
[[nodiscard]] constexpr auto unimodal_search_int(T l, T r, const F& f,
        SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    T x = search_detail::optimum<get_min>(l, r, f, tie, comp);
    return std::make_pair(x, search_detail::evaluate(f, x));
}

template<class T, class F, class Compare = std::less<>>
[[nodiscard]] constexpr T argmin_int(T l, T r, const F& f,
        SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    return search_detail::optimum<true>(l, r, f, tie, comp);
}

template<class T, class F, class Compare = std::less<>>
[[nodiscard]] constexpr T argmax_int(T l, T r, const F& f,
        SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    return search_detail::optimum<false>(l, r, f, tie, comp);
}

template<class T, class F, class Compare = std::less<>>
[[nodiscard]] constexpr auto minimize_int(T l, T r, const F& f,
        SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    return unimodal_search_int<true>(l, r, f, tie, comp);
}

template<class T, class F, class Compare = std::less<>>
[[nodiscard]] constexpr auto maximize_int(T l, T r, const F& f,
        SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    return unimodal_search_int<false>(l, r, f, tie, comp);
}

template<class T, class F, class Compare = std::less<>>
[[nodiscard]] constexpr std::pair<T, T> argmin_range(T l, T r, const F& f, const Compare& comp = {}) {
    T a = argmin_int(l, r, f, SearchTie::Left, comp);
    return {a, T(argmin_int(a, r, f, SearchTie::Right, comp) + 1)};
}

template<class T, class F, class Compare = std::less<>>
[[nodiscard]] constexpr std::pair<T, T> argmax_range(T l, T r, const F& f, const Compare& comp = {}) {
    T a = argmax_int(l, r, f, SearchTie::Left, comp);
    return {a, T(argmax_int(a, r, f, SearchTie::Right, comp) + 1)};
}

template<class T, class F, class Compare = std::less<>>
[[nodiscard]] auto minimize_real(T l, T r, const F& f, int itr = 100,
        T abs_eps = 0, T rel_eps = 0, SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    return golden_section_search<true>(l, r, f, itr, abs_eps, rel_eps, tie, comp);
}

template<class T, class F, class Compare = std::less<>>
[[nodiscard]] auto maximize_real(T l, T r, const F& f, int itr = 100,
        T abs_eps = 0, T rel_eps = 0, SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    return golden_section_search<false>(l, r, f, itr, abs_eps, rel_eps, tie, comp);
}

template<class T, class F, class Compare = std::less<>>
[[nodiscard]] T argmin_real(T l, T r, const F& f, int itr = 100,
        T abs_eps = 0, T rel_eps = 0, SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    return minimize_real(l, r, f, itr, abs_eps, rel_eps, tie, comp).first;
}

template<class T, class F, class Compare = std::less<>>
[[nodiscard]] T argmax_real(T l, T r, const F& f, int itr = 100,
        T abs_eps = 0, T rel_eps = 0, SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    return maximize_real(l, r, f, itr, abs_eps, rel_eps, tie, comp).first;
}

#endif // unimodal_search_HPP
