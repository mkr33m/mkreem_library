#ifndef convex_search_HPP
#define convex_search_HPP

#include "unimodal_search.hpp"

// 離散凸関数の最小化。差分そのものを計算せず、隣接する値を比較する。
template<class T, class F, class Compare = std::less<>>
[[nodiscard]] constexpr auto convex_search(T l, T r, const F& f,
        SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    return minimize_int(l, r, f, tie, comp);
}

#endif // convex_search_HPP
