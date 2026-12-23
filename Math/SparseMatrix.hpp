#ifndef SparseMatrix_HPP
#define SparseMatrix_HPP

#include "Matrix.hpp"

// CSR 形式。入力の重複は加法で重ね合わせ、同じ行の項の順序を保つ。
template <typename Ops>
class SparseMatrix {
public:
    using T = typename Ops::T;
    struct Entry { int row, col; T value; };
private:
    int n, m;
    std::vector<std::size_t> offset;
    std::vector<int> column;
    std::vector<T> values;

public:
    SparseMatrix(int n, int m, const std::vector<Entry>& entries) : n(n), m(m) {
        if (n < 0 || m < 0) throw std::length_error("matrix size");
        offset.resize(std::size_t(n) + 1);
        for (const auto& e : entries) {
            assert(0 <= e.row && e.row < n && 0 <= e.col && e.col < m);
            ++offset[e.row + 1];
        }
        for (int i = 0; i < n; ++i) offset[i+1] += offset[i];
        auto index = offset;
        column.resize(entries.size());
        values.resize(entries.size(), Ops::zero());
        for (const auto& e : entries) {
            auto k = index[e.row]++;
            column[k] = e.col;
            values[k] = e.value;
        }
    }
    int rows() const { return n; }
    int cols() const { return m; }
    std::vector<T> apply(const std::vector<T>& x) const {
        assert(x.size() == std::size_t(m));
        std::vector<T> y(n, Ops::zero());
        for (int i = 0; i < n; ++i)
            for (auto k = offset[i]; k < offset[i+1]; ++k)
                y[i] = Ops::add(y[i], Ops::mul(values[k], x[column[k]]));
        return y;
    }
    Matrix<Ops> operator*(const Matrix<Ops>& b) const {
        assert(m == b.rows());
        const int l = b.cols();
        if constexpr (matrix_detail::fast_mod<Ops>) {
            // 重複を含めて 1/4 以上なら、密行列化の領域は入力サイズの定数倍以内。
            if (n >= 16 && m >= 8 && l >= 16 &&
                values.size() >= (std::uint64_t(n)*m + 3)/4) {
                Matrix<Ops> a(n, m);
                for (int i = 0; i < n; ++i)
                    for (auto k = offset[i]; k < offset[i+1]; ++k)
                        a(i, column[k]) += values[k];
                return a * b;
            }
        }
        Matrix<Ops> c(n, b.cols());
        if (!l || values.empty()) return c;
        if constexpr (matrix_detail::fast_mod<Ops>) {
            using Mod = matrix_detail::LazyMod<T::mod()>;
            std::vector<matrix_detail::U64> s(l);
            for (int i = 0; i < n; ++i) {
                if (offset[i] == offset[i+1]) continue;
                std::fill(s.begin(), s.end(), 0);
                int count = 0;
                for (auto k = offset[i]; k < offset[i+1]; ++k) {
                    const matrix_detail::U64 x = values[k].val();
                    const T* src = &b(column[k], 0);
                    for (int j = 0; j < l; ++j) s[j] += x * src[j].val();
                    if (++count == Mod::batch) {
                        for (auto& v : s) v = Mod::reduce(v);
                        count = 0;
                    }
                }
                for (int j = 0; j < l; ++j) c(i, j) = T::raw(s[j] % T::mod());
            }
            return c;
        }
        for (int i = 0; i < n; ++i)
            for (auto k = offset[i]; k < offset[i+1]; ++k)
                for (int j = 0; j < b.cols(); ++j)
                    c(i, j) = Ops::add(c(i, j), Ops::mul(values[k], b(column[k], j)));
        return c;
    }
    Matrix<Ops> operator*(const SparseMatrix& b) const {
        assert(m == b.n);
        Matrix<Ops> c(n, b.m);
        for (int i = 0; i < n; ++i)
            for (auto k = offset[i]; k < offset[i+1]; ++k) {
                int r = column[k];
                for (auto t = b.offset[r]; t < b.offset[r+1]; ++t) {
                    int j = b.column[t];
                    c(i, j) = Ops::add(c(i, j), Ops::mul(values[k], b.values[t]));
                }
            }
        return c;
    }
};

#endif // SparseMatrix_HPP
