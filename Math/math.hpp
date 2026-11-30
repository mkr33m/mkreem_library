#ifndef math_HPP
#define math_HPP

#include "../Others/macros.hpp"
#include <cassert>

namespace math {

    ll pow(ll N, ll e) {
        assert(e >= 0);
        ll res = 1;
        while (e) {
            if (e & 1) {
                res *= N;
            }
            e >>= 1;
            if (e != 0) {
                N *= N;
            }
        }
        return res;
    }

    template <typename T>
    T floor (const T& x, const T& m) {
        assert(m > 0);
        return x / m - (x % m < 0);
    }

    template <typename T>
    T ceil (const T& x, const T& m) {
        assert(m > 0);
        return x / m + (x % m > 0);
    }

    /**
     * @brief floor(sqrt(N)) を求める
     */
    template <typename T>
    T sqrt_floor(T N) {
        assert(N >= 0);
        if (N < 2) {
            return N;
        }
        T R = static_cast<T>(std::sqrt(static_cast<long double>(N)));
        while (R > N / R) {
            --R;
        }
        while (R + 1 <= N / (R + 1)) {
            ++R;
        }
        return R;
    }

    /**
     * @brief ceil(sqrt(N)) を求める
     */
    template <typename T>
    T sqrt_ceil(T N) {
        T R = sqrt_floor(N);
        if (R * R == N) {
            return R;
        }
        return R + 1;
    }

    int log2_floor(ll N) {
        int res = -1;
        while (N != 0) {
            res++;
            N /= 2;
        }
        return res;
    }

} // namespace math

#endif // math_HPP