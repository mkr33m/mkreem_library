#ifndef bin_search_HPP
#define bin_search_HPP

#include <cassert>
#include <cmath>
#include <limits>
#include <type_traits>

template <typename T, typename F>
T bisect(T& ok, T& ng, const F& f) {
    using U = std::make_unsigned_t<T>;
    while (true) {
        U distance = ng < ok ? U(U(ok) - U(ng)) : U(U(ng) - U(ok));
        T half = static_cast<T>(distance / 2);
        if (half == 0) {
            break;
        }
        T mid = ng < ok ? ng + half : ng - half;
        (f(mid) ? ok : ng) = mid;
    }
    return ok;
}

template <typename T, typename F>
T bisect_real(T& ok, T& ng, const F& f, int itr = 80) {
    assert(itr >= 0);
    constexpr T max_half = std::numeric_limits<T>::max() / 2;
    while (itr--) {
        T mid = std::abs(ok) <= max_half && std::abs(ng) <= max_half
              ? (ok + ng) / 2 : ok / 2 + ng / 2;
        (f(mid) ? ok : ng) = mid;
    }
    return ok;
}

#endif // bisect_HPP