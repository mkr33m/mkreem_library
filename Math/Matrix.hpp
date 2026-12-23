#ifndef Matrix_HPP
#define Matrix_HPP

#include <cassert>
#include <initializer_list>
#include <istream>
#include <ostream>
#include "LinearAlgebra.hpp"

namespace matrix_detail {
inline int dimension(std::size_t n) {
    if (n > std::size_t(std::numeric_limits<int>::max())) throw std::length_error("matrix dimension");
    return int(n);
}
inline std::size_t area(int n, int m) {
    if (n < 0 || m < 0 || (m && std::size_t(n) > std::numeric_limits<std::size_t>::max() / m))
        throw std::length_error("matrix size");
    return std::size_t(n) * m;
}
template <typename I>
U64 exponent(I k) {
    static_assert(std::is_integral_v<I> && sizeof(I) <= sizeof(U64), "Expected a 64-bit or smaller integer");
    if constexpr (std::is_signed_v<I>)
        if (k < 0) throw std::invalid_argument("negative exponent");
    return U64(k);
}

template <typename Mat>
Mat power(Mat base, U64 k) {
    if (!k) return Mat::identity(base.rows());
    while (!(k & 1)) {
        base *= base;
        k >>= 1;
    }
    Mat result = base;
    while (k >>= 1) {
        base *= base;
        if (k & 1) result *= base;
    }
    return result;
}

// 上位から最大 4 ビットずつ読む。必要な奇数乗の準備も含め積の回数を最小化する。
template <typename Mat>
Mat window_power(const Mat& a, U64 k) {
    int bits = 0;
    for (auto x = k; x; x >>= 1) ++bits;
    auto window = [k](int end, int width) {
        int start = std::max(0, end - width);
        while (!((k >> start) & 1)) ++start;
        return std::pair<int,int>{start, int((k >> start) & ((1u << (end - start)) - 1))};
    };
    int best = 128, width = 1, largest = 1;
    for (int w = 1; w <= 4; ++w) {
        int cost = 0, high = 1;
        for (int i = bits; i;) {
            if (!((k >> (i - 1)) & 1)) {
                --i;
                continue;
            }
            auto [start, digit] = window(i, w);
            cost += i == bits ? start : 1;
            high = std::max(high, digit);
            i = start;
        }
        if (high > 1) cost += 1 + high/2;
        if (cost < best) {
            best = cost;
            width = w;
            largest = high;
        }
    }
    if (width == 1) return power(a, k);
    std::vector<Mat> odd;
    odd.reserve(largest/2 + 1);
    odd.push_back(a);
    {
        Mat square = a * a;
        for (int d = 3; d <= largest; d += 2) odd.push_back(odd.back() * square);
    }
    auto [i, first] = window(bits, width);
    Mat result = odd[first/2];
    while (i) {
        if (!((k >> (i - 1)) & 1)) {
            result *= result;
            --i;
            continue;
        }
        auto [start, digit] = window(i, width);
        while (i > start) {
            result *= result;
            --i;
        }
        result *= odd[digit/2];
    }
    return result;
}
} // namespace matrix_detail

template <typename Ops>
struct Matrix {
    using T = typename Ops::T;
    using Vector = std::vector<T>;
    using Basis = std::vector<Vector>;

private:
    int n_ = 0, m_ = 0;
    Vector val;
    static constexpr long double default_eps = matrix_detail::tolerance<T>();

    template <typename Self>
    struct Row {
        Self& a;
        int i;
        decltype(auto) operator[](int j) const { return a(i, j); }
    };

    template <typename Rows>
    void assign_rows(const Rows& a) {
        n_ = matrix_detail::dimension(a.size());
        m_ = n_ ? matrix_detail::dimension(a.begin()->size()) : 0;
        val.reserve(matrix_detail::area(n_, m_));
        for (const auto& v : a) {
            if (v.size() != std::size_t(m_)) throw std::invalid_argument("ragged matrix");
            val.insert(val.end(), v.begin(), v.end());
        }
    }

    Basis null_basis(int m, const std::vector<int>& pivots) const {
        return matrix_detail::null_basis(*this, m, pivots, Ops::zero(), Ops::one(),
                                         [](T x) { return Ops::sub(Ops::zero(), x); });
    }

public:
    Matrix() = default;
    Matrix(int n, int m) : Matrix(n, m, Ops::zero()) {}
    Matrix(int n, int m, const T& x) : n_(n), m_(m), val(matrix_detail::area(n, m), x) {}
    Matrix(const std::vector<Vector>& a) { assign_rows(a); }
    Matrix(std::initializer_list<std::initializer_list<T>> a) { assign_rows(a); }

    static Matrix identity(int n) {
        Matrix a(n, n);
        for (int i = 0; i < n; ++i) a(i, i) = Ops::one();
        return a;
    }
    int rows() const { return n_; }
    int cols() const { return m_; }
    typename Vector::reference operator()(int i, int j) {
        assert(0 <= i && i < n_ && 0 <= j && j < m_);
        return val[std::size_t(i) * m_ + j];
    }
    typename Vector::const_reference operator()(int i, int j) const {
        assert(0 <= i && i < n_ && 0 <= j && j < m_);
        return val[std::size_t(i) * m_ + j];
    }
    Row<Matrix> operator[](int i) { assert(0 <= i && i < n_); return {*this, i}; }
    Row<const Matrix> operator[](int i) const { assert(0 <= i && i < n_); return {*this, i}; }
    void set(int i, int j, T x) { (*this)(i, j) = x; }
    T get(int i, int j) const { return (*this)(i, j); }
    void fill(const T& x) { std::fill(val.begin(), val.end(), x); }
    Vector row(int i) const {
        assert(0 <= i && i < n_);
        auto first = val.begin() + std::size_t(i) * m_;
        return Vector(first, first + m_);
    }
    Vector col(int j) const {
        assert(0 <= j && j < m_);
        Vector v;
        v.reserve(n_);
        for (int i = 0; i < n_; ++i) v.push_back((*this)(i, j));
        return v;
    }
    T trace() const {
        assert(n_ == m_);
        T x = Ops::zero();
        for (int i = 0; i < n_; ++i) x = Ops::add(x, (*this)(i, i));
        return x;
    }
    Matrix transpose() const {
        Matrix b(m_, n_);
        for (int i = 0; i < n_; ++i)
            for (int j = 0; j < m_; ++j) b(j, i) = (*this)(i, j);
        return b;
    }
    Matrix submatrix(int r1, int r2, int c1, int c2) const {
        assert(0 <= r1 && r1 <= r2 && r2 <= n_ && 0 <= c1 && c1 <= c2 && c2 <= m_);
        Matrix b(r2 - r1, c2 - c1);
        for (int i = r1; i < r2; ++i)
            std::copy_n(val.begin() + std::size_t(i)*m_ + c1, c2-c1,
                        b.val.begin() + std::size_t(i-r1)*(c2-c1));
        return b;
    }
    void swap_rows(int i, int j) {
        assert(0 <= i && i < n_ && 0 <= j && j < n_);
        if (i == j) return;
        auto first = val.begin() + std::size_t(i) * m_;
        std::swap_ranges(first, first + m_, val.begin() + std::size_t(j) * m_);
    }
    void swap_cols(int i, int j) {
        assert(0 <= i && i < m_ && 0 <= j && j < m_);
        if (i == j) return;
        for (int r = 0; r < n_; ++r) {
            auto first = val.begin() + std::size_t(r) * m_;
            std::iter_swap(first + i, first + j);
        }
    }

    bool operator==(const Matrix& b) const { return n_ == b.n_ && m_ == b.m_ && val == b.val; }
    bool operator!=(const Matrix& b) const { return !(*this == b); }
    Matrix& operator+=(const Matrix& b) {
        assert(n_ == b.n_ && m_ == b.m_);
        for (std::size_t i = 0; i < val.size(); ++i) val[i] = Ops::add(val[i], b.val[i]);
        return *this;
    }
    Matrix& operator-=(const Matrix& b) {
        assert(n_ == b.n_ && m_ == b.m_);
        for (std::size_t i = 0; i < val.size(); ++i) val[i] = Ops::sub(val[i], b.val[i]);
        return *this;
    }
    friend Matrix operator+(Matrix a, const Matrix& b) { a += b; return a; }
    friend Matrix operator-(Matrix a, const Matrix& b) { a -= b; return a; }
    Matrix operator*(const Matrix& b) const {
        assert(m_ == b.n_);
        Matrix c(n_, b.m_);
        matrix_detail::multiply<Ops>(val, b.val, c.val, n_, m_, b.m_);
        return c;
    }
    Matrix& operator*=(const Matrix& b) { return *this = *this * b; }
    Vector apply(const Vector& x) const {
        assert(x.size() == std::size_t(m_));
        Vector y(n_, Ops::zero());
        for (int i = 0; i < n_; ++i) {
            if constexpr (matrix_detail::fast_mod<Ops>) {
                using Mod = matrix_detail::LazyMod<T::mod()>;
                matrix_detail::U64 s = 0;
                for (int k = 0; k < m_;) {
                    const int end = k + std::min(Mod::batch, m_ - k);
                    for (; k < end; ++k)
                        s += matrix_detail::U64((*this)(i, k).val()) * x[k].val();
                    s = Mod::reduce(s);
                }
                y[i] = T::raw(s % T::mod());
            } else {
                T s = Ops::zero();
                for (int k = 0; k < m_; ++k) s = Ops::add(s, Ops::mul((*this)(i, k), x[k]));
                y[i] = s;
            }
        }
        return y;
    }
    template <typename I>
    Matrix pow(I k) const {
        assert(n_ == m_);
        auto e = matrix_detail::exponent(k);
        if constexpr (matrix_detail::fast_mod<Ops>) {
            if (e >= 65536 && n_ >= 8 && n_ <= 1024)
                return matrix_detail::window_power(*this, e);
        }
        return matrix_detail::power(*this, e);
    }
    Matrix operator^(long long k) const { return pow(k); }
    Matrix& operator^=(long long k) { return *this = pow(k); }
    template <typename I>
    Vector pow_vec(I exponent, Vector v) const {
        assert(n_ == m_ && v.size() == std::size_t(n_));
        auto k = matrix_detail::exponent(exponent);
        if (!k) return v;
        Matrix base = *this;
        for (;;) {
            if (k & 1) v = base.apply(v);
            if (!(k >>= 1)) return v;
            base *= base;
        }
    }
    template <typename I>
    std::pair<Matrix, Matrix> pow_and_sum(I exponent) const {
        assert(n_ == m_);
        auto k = matrix_detail::exponent(exponent);
        if (!k) return {identity(n_), Matrix(n_, n_)};
        Matrix p = *this, s = identity(n_);
        matrix_detail::U64 mask = 1;
        while (mask <= k / 2) mask <<= 1;
        while (mask >>= 1) {
            s += p * s;
            p *= p;
            if (k & mask) {
                s += p;
                p *= *this;
            }
        }
        return {std::move(p), std::move(s)};
    }
    template <typename I>
    Matrix pow_sum(I exponent) const {
        assert(n_ == m_);
        auto k = matrix_detail::exponent(exponent);
        if (!k) return Matrix(n_, n_);
        // 最後の A^k を作らない。有限な和に不要なオーバーフローを避ける。
        auto [p, s] = pow_and_sum(k - 1);
        s += p;
        return s;
    }

    Matrix gaussian_elimination(long double eps = default_eps) const {
        Matrix a = *this;
        matrix_detail::eliminate<Ops>(a, m_, false, eps);
        return a;
    }
    Matrix rref(long double eps = default_eps) const {
        Matrix a = *this;
        matrix_detail::eliminate<Ops>(a, m_, true, eps);
        return a;
    }
    int rank(long double eps = default_eps) const {
        Matrix a = *this;
        return int(matrix_detail::eliminate<Ops>(a, m_, false, eps, false).size());
    }
    T det(long double eps = default_eps) const {
        assert(n_ == m_);
        Matrix a = *this;
        T d = Ops::one();
        matrix_detail::eliminate<Ops>(a, m_, false, eps, false, &d);
        return d;
    }
    std::optional<Matrix> inv(long double eps = default_eps) const {
        assert(n_ == m_);
        Matrix a(n_, matrix_detail::dimension(2ULL * m_));
        for (int i = 0; i < n_; ++i) {
            for (int j = 0; j < m_; ++j) a(i, j) = (*this)(i, j);
            a(i, m_ + i) = Ops::one();
        }
        if (int(matrix_detail::eliminate<Ops>(a, m_, true, eps).size()) != n_) return std::nullopt;
        return a.submatrix(0, n_, m_, 2 * m_);
    }
    std::optional<LinearSolution<T>> solve(const Vector& b, long double eps = default_eps) const {
        assert(b.size() == std::size_t(n_));
        Matrix a(n_, matrix_detail::dimension(std::size_t(m_) + 1));
        for (int i = 0; i < n_; ++i) {
            for (int j = 0; j < m_; ++j) a(i, j) = (*this)(i, j);
            a(i, m_) = b[i];
        }
        auto pivots = matrix_detail::eliminate<Ops>(a, m_, true, eps);
        for (int i = int(pivots.size()); i < n_; ++i)
            if (!(a(i, m_) == Ops::zero())) return std::nullopt;
        Vector x(m_, Ops::zero());
        for (int i = 0; i < int(pivots.size()); ++i) x[pivots[i]] = a(i, m_);
        return LinearSolution<T>{std::move(x), a.null_basis(m_, pivots)};
    }
    Basis kernel(long double eps = default_eps) const {
        Matrix a = *this;
        auto pivots = matrix_detail::eliminate<Ops>(a, m_, true, eps);
        return a.null_basis(m_, pivots);
    }
    Basis image(long double eps = default_eps) const {
        Matrix a = *this;
        Basis basis;
        for (int j : matrix_detail::eliminate<Ops>(a, m_, false, eps, false))
            basis.push_back(col(j));
        return basis;
    }

    friend std::istream& operator>>(std::istream& in, Matrix& a) {
        for (std::size_t i = 0; i < a.val.size(); ++i) {
            if constexpr (matrix_detail::is_static_mint<T> || matrix_detail::is_dynamic_mint<T>) {
                long long v;
                if (!(in >> v)) break;
                a.val[i] = T(v);
            } else {
                T v = Ops::zero();
                if (!(in >> v)) break;
                a.val[i] = v;
            }
        }
        return in;
    }
    friend std::ostream& operator<<(std::ostream& out, const Matrix& a) {
        for (int i = 0; i < a.n_; ++i) {
            if (i) out << '\n';
            for (int j = 0; j < a.m_; ++j) {
                if (j) out << ' ';
                if constexpr (matrix_detail::is_static_mint<T> || matrix_detail::is_dynamic_mint<T>)
                    out << a(i, j).val();
                else out << a(i, j);
            }
        }
        return out;
    }
};

template <typename Ops>
std::vector<typename Ops::T> mat_mul_vec(const Matrix<Ops>& a, const std::vector<typename Ops::T>& x) {
    return a.apply(x);
}

// ここからアフィン変換
template<typename T = int>
Matrix<AddMulOps<T>> shift(T dx, T dy) {
    Matrix<AddMulOps<T>> A = Matrix<AddMulOps<T>>::identity(3);
    A.set(0, 2, dx);
    A.set(1, 2, dy);
    return A;
}
// 時計回り
template<typename T = int>
Matrix<AddMulOps<T>> rot_cw() {
    Matrix<AddMulOps<T>> A(3, 3);
    A.set(0, 1, 1);
    A.set(1, 0, -1);
    A.set(2, 2, 1);
    return A;
}
// 反時計回り
template<typename T = int>
Matrix<AddMulOps<T>> rot_ccw() {
    Matrix<AddMulOps<T>> A(3, 3);
    A.set(0, 1, -1);
    A.set(1, 0, 1);
    A.set(2, 2, 1);
    return A;
}
// x=p に関する反転
template<typename T = int>
Matrix<AddMulOps<T>> reflect_x_eq(T p) { 
    Matrix<AddMulOps<T>> A = Matrix<AddMulOps<T>>::identity(3);
    A.set(0, 0, -1);
    A.set(0, 2, 2 * p);
    return A;
}
// y=p に関する反転
template<typename T = int>
Matrix<AddMulOps<T>> reflect_y_eq(T p) { 
    Matrix<AddMulOps<T>> A = Matrix<AddMulOps<T>>::identity(3);
    A.set(1, 1, -1);
    A.set(1, 2, 2 * p);
    return A;
}

template <typename T>
using Mat = Matrix<AddMulOps<T>>;

#endif // Matrix_HPP
