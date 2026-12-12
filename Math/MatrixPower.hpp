#ifndef MatrixPower_HPP
#define MatrixPower_HPP

#include "Matrix.hpp"

template <typename Ops>
class MatrixPower {
    using Mat = Matrix<Ops>;
    using Vector = typename Mat::Vector;
    int n;
    matrix_detail::U64 limit;
    std::vector<Mat> powers;

    template <typename I>
    matrix_detail::U64 check(I k) const {
        auto x = matrix_detail::exponent(k);
        if (x > limit) throw std::out_of_range("exponent exceeds precomputed limit");
        return x;
    }

public:
    template <typename I>
    MatrixPower(const Mat& a, I max_k) : n(a.rows()), limit(matrix_detail::exponent(max_k)) {
        assert(n == a.cols());
        if (!limit) return;
        powers.push_back(a);
        for (auto k = limit >> 1; k; k >>= 1)
            powers.push_back(powers.back() * powers.back());
    }

    template <typename I>
    Mat pow(I exponent) const {
        auto k = check(exponent);
        if (!k) return Mat::identity(n);
        int i = 0;
        while (!(k & 1)) ++i, k >>= 1;
        Mat p = powers[i];
        while (k >>= 1) {
            ++i;
            if (k & 1) p *= powers[i];
        }
        return p;
    }

    template <typename I>
    Vector apply(I exponent, Vector v) const {
        assert(v.size() == std::size_t(n));
        auto k = check(exponent);
        for (int i = 0; k; ++i, k >>= 1)
            if (k & 1) v = powers[i].apply(v);
        return v;
    }
};

#endif // MatrixPower_HPP
