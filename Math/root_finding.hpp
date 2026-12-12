#ifndef root_finding_HPP
#define root_finding_HPP

#include "../Algorithm/bisect.hpp"

// 連続関数の端点での符号が異なれば、単調性を仮定せずに零点を 1 個探せる。
template<class T, class F>
[[nodiscard]] std::optional<T> find_root(T l, T r, const F& f, int itr = 100,
                                         T abs_eps = 0, T rel_eps = 0) {
    search_detail::check_real(l, r, itr, abs_eps, rel_eps);
    if (l > r) throw std::invalid_argument("reversed root interval");
    auto a = search_detail::evaluate(f, l);
    if (a == 0) return l;
    if (l == r) return std::nullopt;
    auto b = search_detail::evaluate(f, r);
    if (b == 0) return r;
    if ((a < 0) == (b < 0)) return std::nullopt;
    while (itr-- && !search_detail::close(l, r, abs_eps, rel_eps)) {
        T m = search_detail::midpoint(l, r);
        if (m == l || m == r) break;
        auto y = search_detail::evaluate(f, m);
        if (y == 0) return m;
        ((a < 0) == (y < 0) ? l : r) = m;
    }
    return search_detail::midpoint(l, r);
}

// f が target に到達する最初の位置を、単調増加・単調減少の両方で探す。
template<class T, class F, class Y>
[[nodiscard]] std::optional<T> inverse_monotone(T l, T r, const F& f, Y target,
                                               int itr = 100, T abs_eps = 0, T rel_eps = 0) {
    search_detail::check_real(l, r, itr, abs_eps, rel_eps);
    if (l > r || !search_detail::finite(target))
        throw std::invalid_argument("invalid inverse interval or target");
    auto a = search_detail::evaluate(f, l);
    if (a == target) return l;
    if (l == r) return std::nullopt;
    bool increasing = a < target;
    auto reached = [&](T x) {
        auto y = search_detail::evaluate(f, x);
        return increasing ? y >= target : y <= target;
    };
    if (!reached(r)) return std::nullopt;
    return bisect_real_eps(r, l, reached, abs_eps, rel_eps, itr);
}

#endif // root_finding_HPP
