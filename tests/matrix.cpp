#include <atcoder/modint>
#include <bitset>
#include <iostream>
#include <random>
#include <sstream>
#include "../Math/BinaryMatrix.hpp"
#include "../Math/MatrixPower.hpp"
#include "../Math/StaticMatrix.hpp"
#include "../Math/SparseMatrix.hpp"

using mint = atcoder::modint998244353;
using F = Mat<mint>;
std::mt19937 rng(123456789);

template <typename E, typename Function>
void throws(Function f) {
    try {
        f();
        assert(false);
    } catch (const E&) {}
}

template <typename Ops>
Matrix<Ops> naive(const Matrix<Ops>& a, const Matrix<Ops>& b) {
    Matrix<Ops> c(a.rows(), b.cols());
    for (int i = 0; i < c.rows(); ++i)
        for (int j = 0; j < c.cols(); ++j)
            for (int k = 0; k < a.cols(); ++k)
                c(i,j) = Ops::add(c(i,j), Ops::mul(a(i,k), b(k,j)));
    return c;
}

// 独立な掃き出し法。列を右から選んでも階数と行列式は不変。
template <typename T>
int reference_rank(Mat<T> a, T* det = nullptr) {
    int r = 0;
    if (det) *det = 1;
    for (int j = a.cols()-1; j >= 0; --j) {
        int p = r;
        while (p < a.rows() && a(p,j) == T(0)) ++p;
        if (p == a.rows()) continue;
        a.swap_rows(p, r);
        if (det) *det *= a(r,j) * (p == r ? 1 : -1);
        for (int i = r+1; i < a.rows(); ++i) {
            T x = a(i,j) / a(r,j);
            for (int k = 0; k <= j; ++k) a(i,k) -= x * a(r,k);
        }
        ++r;
    }
    if (det) {
        if (r < a.cols()) *det = 0;
        if ((r / 2) % 2) *det = -*det;
    }
    return r;
}

template <int P>
void mod_cases() {
    using T = atcoder::static_modint<P>;
    using M = Mat<T>;
    for (int k : {1, 7, 8, 9, 10, 17, 32, 33, 129, 257, 513, 2048, 2049}) {
        int n = 19, m = k % 3 ? 31 : 131;
        if (k >= 2048) m = 17;
        M a(n,k), b(k,m);
        for (int trial = 0; trial < 3; ++trial) {
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < k; ++j)
                    a(i,j) = trial == 0 ? P-1 : trial == 1 || rng()%20 == 0 ? rng() : 0;
            for (int i = 0; i < k; ++i)
                for (int j = 0; j < m; ++j) b(i,j) = trial ? rng() : P-1;
            auto c = naive(a,b);
            assert(a*b == c && a.apply(b.col(0)) == c.col(0));
            std::vector<T> x, y, z(n*m);
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < k; ++j) x.push_back(a(i,j));
            for (int i = 0; i < k; ++i)
                for (int j = 0; j < m; ++j) y.push_back(b(i,j));
            matrix_detail::mod_product(x.data(),y.data(),z.data(),n,k,m);
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < m; ++j) assert(z[i*m+j] == c(i,j));
        }
    }
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    if (__builtin_cpu_supports("avx2")) {
        // 再帰の葉を 6 行・8 列のどちらでも割り切れないサイズにする。
        constexpr int n = 88;
        M a(n,n), b(n,n);
        std::vector<T> x(n*n), y(n*n), z(n*n), work(n*n);
        for (int i = 0; i < n*n; ++i) {
            x[i] = a(i/n,i%n) = rng()%3 ? rng() : P-1;
            y[i] = b(i/n,i%n) = rng()%3 ? rng() : P-1;
        }
        auto expected = naive(a,b);
        for (int depth : {1,2,3}) {
            matrix_detail::strassen(x.data(), y.data(), z.data(), n, work.data(), depth);
            for (int i = 0; i < n*n; ++i) assert(z[i] == expected(i/n,i%n));
        }
    }
#endif
    if constexpr (matrix_detail::prime_mod(P)) {
        M a(55,55);
        for (int i = 0; i < 55; ++i)
            for (int j = 0; j < 55; ++j) a(i,j) = rng();
        T d;
        assert(a.rank() == reference_rank(a, &d) && a.det() == d);
        if (d != T(0)) assert(a * *a.inv() == M::identity(55));
    }
}

void check_linear() {
    for (int trial = 0; trial < 650; ++trial) {
        int n = rng()%14, m = rng()%14;
        F a(n,m), aug(n,m+1);
        F::Vector b(n);
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) aug(i,j) = a(i,j) = trial%3 ? rng()%3 : rng()%2;
            aug(i,m) = b[i] = rng()%2;
        }
        if (n && trial%4 == 0) {
            for (int j = 0; j < m; ++j) aug(n-1,j) = a(n-1,j) = 0;
        }
        int r = reference_rank(a);
        assert(a.rank() == r && a.transpose().rank() == r);
        assert(a.gaussian_elimination().rref() == a.rref());
        auto ker = a.kernel(), im = a.image();
        assert(int(ker.size()) == m-r && int(im.size()) == r);
        assert(reference_rank(F(ker)) == m-r && reference_rank(F(im)) == r);
        for (const auto& v : ker) assert(a.apply(v) == F::Vector(n));
        for (const auto& v : im) {
            bool found = false;
            for (int j = 0; j < m; ++j) found |= v == a.col(j);
            assert(found);
        }
        auto s = a.solve(b);
        assert(bool(s) == (reference_rank(aug) == r));
        if (s) {
            assert(a.apply(s->particular) == b && s->basis == ker);
            assert(s->unique() == (r == m));
        }
        if (n == m) {
            mint d;
            reference_rank(a, &d);
            auto inv = a.inv();
            assert(a.det() == d && bool(inv) == (n == r));
            if (inv) assert(a * *inv == F::identity(n) && *inv * a == F::identity(n));
        }
    }
    Mat<double> f = {{1e-20,1},{1,1}};
    auto inv = *f.inv();
    assert(std::abs((f*inv)(0,0)-1) < 1e-12 && std::abs(f.det()+1) < 1e-12);
    Mat<double> g = {{1,1},{1,1+1e-15}};
    assert(g.rank() == 1 && g.rank(0) == 2 && !g.inv());
    assert(!g.solve({2,3}) && g.solve({2,2}));
    assert(Mat<double>({{1e-25,0},{0,1e25}}).rank() == 2);
    atcoder::modint::set_mod(15);
    throws<std::domain_error>([] { Mat<atcoder::modint>(1,1).inv(); });
    atcoder::modint::set_mod(17);
    assert(Mat<atcoder::modint>({{2}}).inv()->get(0,0) == 9);
}

void check_binary(int n, int m, int k, int density) {
    BinaryMatrix a(n,m), b(m,k);
    auto randomize = [&](BinaryMatrix& x) {
        for (int i = 0; i < x.rows(); ++i)
            for (int j = 0; j < x.cols(); ++j) x(i,j) = int(rng()%100) < density;
    };
    randomize(a);
    randomize(b);
    if (m > 256 && n) {
        for (int i = 0; i < n; ++i) {
            a(i,1) = a(i,9);
            a(i,0) = a(i,15) = a(i,63) = a(i,254) = false;
        }
    }
    auto t = a.transpose();
    assert(t.transpose() == a);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < m; ++j) assert(t.get(j,i) == a.get(i,j));
    assert(a+a == BinaryMatrix(n,m));
    auto c = a*b;
    for (int j = 0; j < k; ++j) {
        std::vector<int> v(m);
        for (int i = 0; i < m; ++i) v[i] = b.get(i,j);
        auto y = a.apply(v);
        for (int i = 0; i < n; ++i) {
            assert(c.get(i,j) == y[i]);
            if (n <= 80 || j < 3) {
                int s = 0;
                for (int l = 0; l < m; ++l) s ^= a.get(i,l) & v[l];
                assert(s == y[i]);
            }
        }
    }
    // 1 成分 1 バイトの独立な簡約形と照合する。
    std::vector<std::vector<unsigned char>> ref(n, std::vector<unsigned char>(m));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < m; ++j) ref[i][j] = a.get(i,j);
    int r = 0;
    auto image = a.image();
    for (int j = 0; j < m; ++j) {
        int p = r;
        while (p < n && !ref[p][j]) ++p;
        if (p == n) continue;
        std::swap(ref[r], ref[p]);
        assert(r < int(image.size()));
        for (int i = 0; i < n; ++i) {
            assert(image[r][i] == a.get(i,j));
            if (i != r && ref[i][j])
                for (int l = j; l < m; ++l) ref[i][l] ^= ref[r][l];
        }
        ++r;
    }
    assert(r == a.rank() && r == int(image.size()));
    auto e = a.rref();
    assert(a.gaussian_elimination().rref() == e);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < m; ++j) assert(e.get(i,j) == ref[i][j]);
    BinaryMatrix::Vector x(m);
    for (auto& v : x) v = rng()%2;
    auto y = mat_mul_vec(a,x);
    auto s = a.solve(y);
    assert(s && a.apply(s->particular) == y && int(s->basis.size()) == m-r);
    assert(s->basis == a.kernel());
    for (auto& v : s->basis) assert(a.apply(v) == std::vector<int>(n));
    if (n == m) {
        assert(a.det() == (n == r) && a.pow(0) == BinaryMatrix::identity(n));
        assert(a.pow(3) == (a*a)*a);
        assert(bool(a.inv()) == (n == r));
        if (n == r) assert(a * *a.inv() == BinaryMatrix::identity(n));
        auto u = BinaryMatrix::identity(n);
        for (int i = 0; i < n; ++i)
            for (int j = i+1; j < n; ++j) u(i,j) = rng()%2;
        assert(*u.inv() * u == BinaryMatrix::identity(n));
    }
}

// 乗法は非可換。比較、減算、除算も定義しない。
struct Blocks {
    struct T { unsigned a, b, c, d; };
    static T zero() { return {0,0,0,0}; }
    static T one() { return {1,0,0,1}; }
    static T add(T x, T y) { return {x.a+y.a,x.b+y.b,x.c+y.c,x.d+y.d}; }
    static T mul(T x, T y) {
        return {x.a*y.a+x.b*y.c, x.a*y.b+x.b*y.d, x.c*y.a+x.d*y.c, x.c*y.b+x.d*y.d};
    }
};

template <typename Ops>
void semiring(Matrix<Ops> a) {
    using M = Matrix<Ops>;
    auto p = M::identity(a.rows());
    M sum(a.rows(),a.cols());
    MatrixPower<Ops> powers(a,10);
    auto x = a.col(0);
    for (int k = 0; k <= 10; ++k) {
        assert(a.pow(k) == p && a.pow_sum(k) == sum && a.pow_and_sum(k) == std::make_pair(p,sum));
        assert(powers.pow(k) == p && powers.apply(k,x) == mat_mul_vec(p,x));
        assert(a.pow_vec(k,x) == p.apply(x));
        sum += p;
        p = naive(p,a);
    }
    throws<std::out_of_range>([&] { powers.apply(11,x); });
    throws<std::invalid_argument>([&] { a.pow(-1); });
}

template <typename T>
void numeric_cases() {
    for (int n : {1,23,24,25,29,48,71}) {
        int m = 97;
        for (int l : {1,15,16,17,24,32,61}) {
            Mat<T> a(n,m), b(m,l);
            std::vector<T> x, y, z(n*l);
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < m; ++j) {
                    a(i,j) = int(rng()%17)-8;
                    x.push_back(a(i,j));
                }
            for (int i = 0; i < m; ++i)
                for (int j = 0; j < l; ++j) {
                    b(i,j) = int(rng()%17)-8;
                    y.push_back(b(i,j));
                }
            auto expected = naive(a,b);
            assert(a*b == expected);
            matrix_detail::product<AddMulOps<T>,false>(x,y,z,n,m,l);
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < l; ++j) assert(z[i*l+j] == expected(i,j));
        }
    }
}

void check_api() {
    Mat<int> a = {{1,2,3},{4,5,6}};
    a[1][0] = a(0,1);
    assert(a.get(1,0) == 2 && a.row(1) == std::vector<int>({2,5,6}));
    a.swap_rows(0,1);
    a.swap_cols(0,2);
    assert(a.submatrix(0,2,1,3) == Mat<int>({{5,2},{2,1}}));
    const auto t = a.transpose();
    assert(t[0][1] == 3 && t.col(0) == a.row(0));
    assert(t.transpose() == a && (a+a)-a == a);
    a.fill(3);
    assert(a == Mat<int>(2,3,3));
    assert(Mat<int>(4,0)*Mat<int>(0,7) == Mat<int>(4,7));
    assert(Mat<int>(0,3) != Mat<int>(3,0));
    throws<std::invalid_argument>([] { Mat<int> b{{1},{1,2}}; });
    throws<std::length_error>([] { Mat<int> b(-1,2); });
    Mat<int> u = std::vector<std::vector<int>>{{1,2},{3,4}};
    u ^= 2;
    assert(u.trace() == 29);
    std::stringstream io;
    io << u;
    F v(2,2);
    io >> v;
    assert(v == F({{7,10},{15,22}}));
    std::vector<int> point{3,5,1};
    assert(mat_mul_vec(shift(2,-1), point) == std::vector<int>({5,4,1}));
    assert((rot_cw<>() * rot_ccw<>()) == Mat<int>::identity(3));
    assert(mat_mul_vec(rot_cw<>(), point) == std::vector<int>({5,-3,1}));
    assert((reflect_x_eq(2) * reflect_y_eq(1)).apply(point) == std::vector<int>({1,-3,1}));
    using U = std::uint64_t;
    auto max_k = std::numeric_limits<U>::max();
    Mat<U> id{{1}};
    assert(id.pow(max_k) == id && id.pow_sum(max_k)(0,0) == max_k);
    assert(MatrixPower<AddMulOps<U>>(id,max_k).apply(max_k,{3})[0] == 3);
    MatrixPower<AddMulOps<U>> none(id,0);
    assert(none.pow(0) == id);
    throws<std::out_of_range>([&] { none.pow(1); });
    using Op = AddMulOps<int>;
    StaticMatrix<Op,2> fixed;
    fixed[0] = {1,1};
    fixed[1] = {1,0};
    assert(fixed.pow(5).apply({1,0})[0] == 8);
    SparseMatrix<Op> s(2,3,{{0,2,1},{0,2,3},{1,0,4}});
    SparseMatrix<Op> b(3,2,{{2,0,2},{0,1,1}});
    assert(s.apply({1,2,3}) == std::vector<int>({12,4}));
    assert(s*b == Mat<int>({{8,0},{0,4}}));
    assert(s*Mat<int>::identity(3) == Mat<int>({{0,0,4},{4,0,0}}));

    Matrix<Blocks> x(13,13), y(13,13);
    x(0,0) = {0,1,0,0};
    y(0,0) = {0,0,1,0};
    assert((x*y)(0,0).a == 1 && (y*x)(0,0).d == 1);
    assert(x.pow_sum(3)(0,0).b == 1 && x.pow_vec(1,y.col(0))[0].a == 1);
    semiring<AddMulOps<mint>>({{1,2},{3,4}});
    semiring<MinPlusOps>({{LLINF,-2},{3,LLINF}});
    semiring<MaxPlusOps<int>>({{2,-4},{3,4}});
    semiring<BoolOps>({{false,true},{true,true}});
    semiring<XorAndOps<bool>>({{true,true},{true,false}});
    semiring<XorAndOps<unsigned>>({{7,10},{3,5}});
    semiring<OrAndOps<unsigned>>({{7,10},{3,5}});
    semiring<MinMaxOps<int>>({{7,10},{3,-5}});
    semiring<MaxMinOps<int>>({{7,10},{3,-5}});
    assert(Matrix<XorAndOps<bool>>({{1,1},{1,0}}).det());
    assert(XorAndOps<unsigned>::one() == ~0u && OrAndOps<std::bitset<71>>::one().count() == 71);
    static_assert(std::is_same_v<MaxPlusOps<int>::T,int>);
    assert(MaxPlusOps<>::zero() == -LLINF);
    assert(MinPlusOps::mul(LLINF, -1) == LLINF && MinPlusOps::mul(LLINF-2,1) == LLINF-1);
    assert(MaxPlusOps<int>::mul(MaxPlusOps<int>::zero(),1) == MaxPlusOps<int>::zero());
    throws<std::overflow_error>([] { MinPlusOps::mul(LLINF-1,1); });
    throws<std::overflow_error>([] { MinPlusOps::mul(std::numeric_limits<long long>::min(),-1); });
    throws<std::overflow_error>([] { MaxPlusOps<>::mul(-LLINF+1,-1); });
    throws<std::overflow_error>([] { MaxPlusOps<int>::mul(std::numeric_limits<int>::max(),1); });
    assert(!BinaryMatrix(2,0).solve({0,1}));
    assert(BinaryMatrix(0,9).kernel().size() == 9);
    assert(BinaryMatrix({"01","10"}).pow(2) == BinaryMatrix::identity(2));
}

template <typename T>
struct ReferenceOps : AddMulOps<T> {};

template <int P>
void check_panels() {
    using T = atcoder::static_modint<P>;
    using M = Mat<T>;
    for (int m : {7,8,9,17,31,33,67}) {
        for (int n : {16, 23, 37}) {
            M a(n,m);
            Matrix<ReferenceOps<T>> ref(n,m);
            for (int i = 1; i < n; ++i)
                for (int j = 1; j < m; ++j)
                    if (j % 5 != 2) ref(i,j) = a(i,j) = rng();
            const auto e = a.rref();
            const auto f = ref.rref();
            assert(a.rank() == reference_rank(a));
            for (int i = 0; i < n; ++i) assert(e.row(i) == f.row(i));
            std::vector<T> x(m, T(P-1));
            auto b = a.apply(x);
            auto s = a.solve(b);
            assert(s && a.apply(s->particular) == b && s->basis == ref.kernel());
            b[0] = 1;
            assert(!a.solve(b));
        }
    }
}

void check_fast_paths() {
    std::ostringstream empty;
    empty << BinaryMatrix(0, std::numeric_limits<int>::max());
    assert(empty.str().empty());
    // 17 ワード幅で第 0 ワードだけが零の場合にも密な部分を拾う。
    int nonzero = 0;
    for (int i = 0; i < 64; ++i) {
        auto j = matrix_detail::sample_index(1024 * 17, i);
        assert(j < 1024 * 17);
        nonzero += j % 17 != 0;
    }
    assert(nonzero >= 48);
    for (int n : {16,17,18,19,20,21}) {
        using S = SparseMatrix<AddMulOps<mint>>;
        for (int count : {0, 12, 31, 67}) {
            std::vector<S::Entry> entries;
            F a(n,67), b(67, n + 2);
            for (int i = 1; i < n; ++i)
                for (int t = 0; t < count; ++t) {
                    int j = rng()%67;
                    mint v = t%3 ? rng() : mint::mod()-1;
                    entries.push_back({i,j,v});
                    a(i,j) += v;
                }
            for (int i = 0; i < 67; ++i)
                for (int j = 0; j < b.cols(); ++j) b(i,j) = rng();
            auto expected = naive(a,b);
            assert(a*b == expected && S(n,67,entries)*b == expected);
            assert(S(n,67,entries)*F(67,0) == F(n,0));
        }
    }
    F a(13,13);
    for (int i = 0; i < 13; ++i)
        for (int j = 0; j < 13; ++j) a(i,j) = rng();
    std::mt19937_64 gen(47);
    for (auto k : {0ULL, 1ULL, 65535ULL, 65536ULL, 1ULL<<63, ~0ULL, 1000000000000000000ULL})
        assert(a.pow(k) == matrix_detail::power(a,k));
    for (int t = 0; t < 32; ++t) {
        auto k = gen();
        assert(a.pow(k) == matrix_detail::power(a,k));
    }
    for (int m : {1,63,64,65,127,128,129,319}) {
        std::string row(m,'0');
        for (char& ch : row) ch = char('0' + rng()%2);
        BinaryMatrix matrix({row,row}), b(2,m);
        std::stringstream io;
        io << matrix;
        assert(io.str() == row + "\n" + row);
        assert((io >> b) && b == matrix);
        for (int j : {0,m/2,m-1})
            for (char ch : {'2','x'}) {
                std::string bad = row;
                bad[j] = ch;
                std::istringstream input(bad);
                BinaryMatrix dst(1,m);
                input >> dst;
                assert(input.fail() && dst == BinaryMatrix(1,m));
            }
    }
}

int main() {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512ifma"))
        std::cout << "testing AVX-512 IFMA\n";
    if (__builtin_cpu_supports("avx2")) std::cout << "testing AVX2 and Strassen\n";
#endif
    check_fast_paths();
    check_panels<998244353>();
    check_panels<2147483647>();
    check_panels<2>();
    check_binary(789,319,33,49);
    check_api();
    check_linear();
    numeric_cases<int>();
    numeric_cases<unsigned>();
    numeric_cases<float>();
    numeric_cases<double>();
    mod_cases<998244353>();
    mod_cases<1000000007>();
    mod_cases<1073741825>();
    mod_cases<2147483647>();
    mod_cases<2>();
    mod_cases<1>();
    mod_cases<1000>();
    for (int k : {0,1,2,31,32,33,63,64,65,127,128,129,255,256,257,319})
        check_binary(k,k,k,50);
    for (int i = 0; i < 110; ++i) check_binary(rng()%77,rng()%80,rng()%83,rng()%101);
    check_binary(300,521,65,3);
    check_binary(281,512,129,49);
    check_binary(789,131,128,51);
    check_binary(777,137,195,50);
    check_binary(258,271,7,0);
    std::cout << "matrix regressions passed\n";
}
