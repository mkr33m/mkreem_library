#ifndef mkreem_detail_unimodal_HPP
#define mkreem_detail_unimodal_HPP

#include "../bisect.hpp"
#include <functional>

enum class SearchTie { Left, Right };

namespace search_detail {
template<class T>
constexpr auto width(T l, T r) {
    static_assert(integer<T>);
    using U = std::make_unsigned_t<T>;
    if (l >= r) throw std::invalid_argument("empty optimization interval");
    return U(U(r) - U(l));
}

// a は左、b は右の評価値。比較は 1 回で、等価なときだけ tie に従う。
template<bool get_min, class Compare>
struct Order {
    SearchTie tie;
    const Compare& comp;

    template<class Y>
    constexpr bool left(const Y& a, const Y& b) const {
        if constexpr (get_min)
            return tie == SearchTie::Left ? !comp(b, a) : comp(a, b);
        else
            return tie == SearchTie::Left ? !comp(a, b) : comp(b, a);
    }
};

template<class T>
T interpolate(T l, T r, T t) {
#if defined(__cpp_lib_interpolate)
    return std::lerp(l, r, t);
#else
    if (l < 0 && r > 0) return (1 - t) * l + t * r;
    return l + (r - l) * t;
#endif
}

// 端点と中点、最後に残った既評価の候補を比較する。
template<class T, class F, class Order, class... Samples>
auto finish(T l, T r, const F& f, const Order& order, const Samples&... samples) {
    auto best = std::make_pair(l, evaluate(f, l));
    auto consider = [&](const auto& p) {
        if (p.first < best.first ? order.left(p.second, best.second)
                                : !order.left(best.second, p.second)) best = p;
    };
    (consider(samples), ...);
    T m = search_detail::midpoint(l, r);
    if (l < m && m < r && ((m != samples.first) && ...))
        consider(std::make_pair(m, evaluate(f, m)));
    if (l != r) consider(std::make_pair(r, evaluate(f, r)));
    return best;
}

template<class T>
void check_interval(T l, T r, int itr, T abs_eps, T rel_eps) {
    check_real(l, r, itr, abs_eps, rel_eps);
    if (l > r) throw std::invalid_argument("reversed optimization interval");
}
} // namespace search_detail

#endif // mkreem_detail_unimodal_HPP
