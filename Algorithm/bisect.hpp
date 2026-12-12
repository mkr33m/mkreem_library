#ifndef bisect_HPP
#define bisect_HPP

#include <cmath>
#include <limits>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace search_detail {
template<class T>
inline constexpr bool integer = std::is_integral_v<T> && !std::is_same_v<T, bool>;

template<class T>
constexpr T midpoint(T a, T b) {
#if defined(__cpp_lib_interpolate)
    return std::midpoint(a, b);
#else
    // C++17 でも差のオーバーフローを避け、整数の端数は a 側へ丸める。
    if constexpr (integer<T>) {
        using U = std::make_unsigned_t<T>;
        T half = static_cast<T>((a < b ? U(U(b) - U(a)) : U(U(a) - U(b))) / 2);
        return a < b ? a + half : a - half;
    } else {
        constexpr T half = std::numeric_limits<T>::max() / 2;
        return (-half <= a && a <= half && -half <= b && b <= half)
            ? (a + b) / 2 : a / 2 + b / 2;
    }
#endif
}

template<class T>
constexpr bool finite(T x) {
    return std::numeric_limits<T>::lowest() <= x && x <= std::numeric_limits<T>::max();
}

template<class F, class T>
constexpr auto evaluate(const F& f, T x) {
    auto y = f(x);
    if constexpr (std::is_floating_point_v<decltype(y)>) {
        if (!finite(y)) throw std::domain_error("non-finite function value");
    }
    return y;
}

template<class T>
constexpr void check_real(T a, T b, int itr, T abs_eps, T rel_eps) {
    static_assert(std::is_floating_point_v<T>, "floating-point endpoints required");
    if (!finite(a) || !finite(b) || itr < 0 || !finite(abs_eps) || !finite(rel_eps)
            || abs_eps < 0 || rel_eps < 0) {
        throw std::invalid_argument("invalid search endpoints, iterations or tolerance");
    }
}

// |a-b| <= max(abs_eps, rel_eps * max(|a|, |b|))。異符号では幅が型を超え得る。
template<class T>
constexpr bool close(T a, T b, T abs_eps, T rel_eps) {
    if (a == b) return true;
    if (abs_eps == 0 && rel_eps == 0) return false;
    T x = a < 0 ? -a : a, y = b < 0 ? -b : b;
    if (x < y) { T t = x; x = y; y = t; }
    if ((a < 0) != (b < 0))
        return (x <= abs_eps && y <= abs_eps - x) || (rel_eps >= 1 && y / x <= rel_eps - 1);
    return x - y <= abs_eps || (rel_eps > 0 && (x - y) / x <= rel_eps);
}

template<class T, class F>
constexpr T bisect_real_impl(T& ok, T& ng, const F& f, int itr, T abs_eps, T rel_eps) {
    check_real(ok, ng, itr, abs_eps, rel_eps);
    while (itr-- && !close(ok, ng, abs_eps, rel_eps)) {
        T mid = search_detail::midpoint(ng, ok);
        if (mid == ng || mid == ok) break;
        (f(mid) ? ok : ng) = mid;
    }
    return ok;
}

// [l, r) の先頭から続く真の区間の終端。番兵 l-1 は作らない。
template<class T, class F>
constexpr T partition(T l, T r, const F& f) {
    static_assert(integer<T>, "non-bool integer required");
    if (r < l) throw std::invalid_argument("reversed search range");
    while (l < r) {
        T m = search_detail::midpoint(l, r);
        if (f(m)) l = m + 1;
        else r = m;
    }
    return l;
}
} // namespace search_detail

// 端点は評価せず、大小順によらず真側と偽側を更新する。
template<class T, class F>
constexpr T bisect(T& ok, T& ng, const F& f) {
    static_assert(search_detail::integer<T>, "non-bool integer required");
    while (true) {
        T mid = search_detail::midpoint(ng, ok);
        if (mid == ng) return ok;
        (f(mid) ? ok : ng) = mid;
    }
}

template<class T, class F>
constexpr T bisect_real(T& ok, T& ng, const F& f, int itr = 80) {
    return search_detail::bisect_real_impl(ok, ng, f, itr, T(0), T(0));
}

template<class T, class F>
[[nodiscard]] constexpr T bisect_value(T ok, T ng, const F& f) {
    return bisect(ok, ng, f);
}

template<class T, class F>
[[nodiscard]] constexpr std::pair<T, T> bisect_bounds(T ok, T ng, const F& f) {
    bisect(ok, ng, f);
    return {ok, ng};
}

template<class T, class F>
[[nodiscard]] constexpr T bisect_real_value(T ok, T ng, const F& f, int itr = 80) {
    return bisect_real(ok, ng, f, itr);
}

template<class T, class F>
[[nodiscard]] constexpr T bisect_real_eps(T ok, T ng, const F& f, T abs_eps,
                                          T rel_eps = 0, int max_itr = 200) {
    return search_detail::bisect_real_impl(ok, ng, f, max_itr, abs_eps, rel_eps);
}

template<class T, class F>
[[nodiscard]] constexpr std::optional<T> first_false(T l, T r, const F& f) {
    T p = search_detail::partition(l, r, f);
    if (p == r) return std::nullopt;
    return p;
}

template<class T, class F>
[[nodiscard]] constexpr std::optional<T> last_true(T l, T r, const F& f) {
    T p = search_detail::partition(l, r, f);
    if (p == l) return std::nullopt;
    return T(p - 1);
}

template<class T, class F>
[[nodiscard]] constexpr std::optional<T> first_true(T l, T r, const F& f) {
    return first_false(l, r, [&](T x) { return !f(x); });
}

template<class T, class F>
[[nodiscard]] constexpr std::optional<T> last_false(T l, T r, const F& f) {
    return last_true(l, r, [&](T x) { return !f(x); });
}

#endif // bisect_HPP
