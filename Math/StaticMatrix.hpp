#ifndef StaticMatrix_HPP
#define StaticMatrix_HPP

#include <array>
#include "Matrix.hpp"

// 小さな固定次元の遷移用。ヒープを使わず、ループの上限をコンパイル時に確定する。
template <typename Ops, int N, int M = N>
class StaticMatrix {
    static_assert(N >= 0 && M >= 0);
public:
    using T = typename Ops::T;
    using Row = std::array<T, M>;
private:
    std::array<Row, N> a;
public:
    StaticMatrix() {
        for (auto& row : a) row.fill(Ops::zero());
    }
    static constexpr int rows() { return N; }
    static constexpr int cols() { return M; }
    Row& operator[](int i) { return a[i]; }
    const Row& operator[](int i) const { return a[i]; }
    static StaticMatrix identity(int n = N) {
        static_assert(N == M);
        assert(n == N);
        (void)n;
        StaticMatrix b;
        for (int i = 0; i < N; ++i) b[i][i] = Ops::one();
        return b;
    }
    template <int K>
    StaticMatrix<Ops, N, K> operator*(const StaticMatrix<Ops, M, K>& b) const {
        StaticMatrix<Ops, N, K> c;
        for (int i = 0; i < N; ++i)
            for (int k = 0; k < M; ++k)
                for (int j = 0; j < K; ++j)
                    c[i][j] = Ops::add(c[i][j], Ops::mul(a[i][k], b[k][j]));
        return c;
    }
    StaticMatrix& operator*=(const StaticMatrix<Ops, M, M>& b) { return *this = *this * b; }
    template <typename I>
    StaticMatrix pow(I k) const {
        static_assert(N == M);
        return matrix_detail::power(*this, matrix_detail::exponent(k));
    }
    std::array<T, N> apply(const Row& v) const {
        std::array<T, N> y;
        y.fill(Ops::zero());
        for (int i = 0; i < N; ++i)
            for (int j = 0; j < M; ++j) y[i] = Ops::add(y[i], Ops::mul(a[i][j], v[j]));
        return y;
    }
};

#endif // StaticMatrix_HPP
