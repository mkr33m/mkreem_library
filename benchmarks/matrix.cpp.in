// See benchmarks/matrix.md. Legacy is generated from the actual baseline by matrix.py.
#include <atcoder/modint>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include "../Math/BinaryMatrix.hpp"
#include "../Math/MatrixPower.hpp"
#include "../Math/StaticMatrix.hpp"
#include "../Math/SparseMatrix.hpp"
#include "legacy.hpp"

using mint = atcoder::modint998244353;
using mint2 = atcoder::modint1000000007;
using Clock = std::chrono::steady_clock;
std::mt19937 gen(20261212);
using U64 = std::uint64_t;

template <class F>
double median(F f) {
    auto run = [&](int count) {
        auto start = Clock::now();
        for (int i = 0; i < count; ++i) {
            auto result = f();
            // 結果の全体が観測され得るようにする。表示やハッシュ計算は計測しない。
            asm volatile("" : : "g"(&result) : "memory");
        }
        return std::chrono::duration<double, std::milli>(Clock::now()-start).count();
    };
    int count = 1;
    while (run(count) < 5 && count < (1 << 20)) count *= 2;
    double times[5];
    for (double& x : times) x = run(count) / count;
    std::sort(times, times+5);
    return times[2];
}

void report(std::string name, int n, int m, int l, int density, double base, double result) {
    std::cout << name << ',' << n << ',' << m << ',' << l << ',' << density << ','
              << std::fixed << std::setprecision(7) << base << ',' << result << ','
              << std::setprecision(3) << base/result << std::endl;
}

template <typename T> T value() {
    if constexpr (matrix_detail::is_static_mint<T>) return T(gen());
    else if constexpr (std::is_same_v<T,double>) return double(int(gen()%201)-100)/128;
    else return T(gen()%11);
}

template <typename T>
void product(std::string name, int n, int m, int l, int density = 100) {
    using Ops = AddMulOps<T>;
    Mat<T> a(n,m), b(m,l);
    legacy::Matrix<Ops> x(n,m), y(m,l);
    std::vector<T> av, bv;
    std::vector<typename SparseMatrix<Ops>::Entry> entries;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < m; ++j) {
            bool keep = int(gen()%100) < density;
            a(i,j) = keep ? value<T>() : T(0);
            x.set(i,j,a(i,j));
            av.push_back(a(i,j));
            if (keep && density < 100) entries.push_back({i,j,a(i,j)});
        }
    for (int i = 0; i < m; ++i)
        for (int j = 0; j < l; ++j) {
            b(i,j) = value<T>();
            y.set(i,j,b(i,j));
            bv.push_back(b(i,j));
        }
    auto slow = x*y;
    auto fast = a*b;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < l; ++j)
            if (slow.get(i,j) != fast(i,j)) std::abort();
    auto baseline = median([&] { return x*y; });
    auto current = median([&] { return a*b; });
    report(name,n,m,l,density,baseline,current);
    if (density < 100) {
        SparseMatrix<Ops> csr(n,m,entries);
        if (csr*b != fast) std::abort();
        report(name+"-csr",n,m,l,density,current,median([&] { return csr*b; }));
        auto v = b.col(0);
        report(name+"-csr-vec",n,m,1,density,median([&] { return a.apply(v); }),
               median([&] { return csr.apply(v); }));
    }
    if constexpr (matrix_detail::is_static_mint<T>) {
        auto portable = median([&] {
            std::vector<T> c(std::size_t(n)*l);
            matrix_detail::mod_product(av.data(),bv.data(),c.data(),n,m,l);
            return c;
        });
        report(name+"-portable",n,m,l,density,portable,current);
    }
}

// 1 段の Strassen。7 回の積はすべて通常のディスパッチを使う。
template <class T>
Mat<T> strassen(const Mat<T>& a, const Mat<T>& b) {
    int n = a.rows(), h = n/2;
    auto p = a.submatrix(0,h,0,h), q = a.submatrix(0,h,h,n);
    auto r = a.submatrix(h,n,0,h), s = a.submatrix(h,n,h,n);
    auto u = b.submatrix(0,h,0,h), v = b.submatrix(0,h,h,n);
    auto w = b.submatrix(h,n,0,h), x = b.submatrix(h,n,h,n);
    auto a1 = (p+s)*(u+x), a2 = (r+s)*u, a3 = p*(v-x), a4 = s*(w-u);
    auto a5 = (p+q)*x, a6 = (r-p)*(u+v), a7 = (q-s)*(w+x);
    Mat<T> c(n,n);
    for (int i = 0; i < h; ++i)
        for (int j = 0; j < h; ++j) {
            c(i,j) = a1(i,j) + a4(i,j) - a5(i,j) + a7(i,j);
            c(i,j+h) = a3(i,j) + a5(i,j);
            c(i+h,j) = a2(i,j) + a4(i,j);
            c(i+h,j+h) = a1(i,j) - a2(i,j) + a3(i,j) + a6(i,j);
        }
    return c;
}

template <class T>
int simple_rank(Mat<T> a) {
    int r = 0;
    for (int j = 0; j < a.cols(); ++j) {
        int p = r;
        while (p < a.rows() && a(p,j) == T(0)) ++p;
        if (p == a.rows()) continue;
        a.swap_rows(p,r);
        T inv = T(1) / a(r,j);
        for (int i = r+1; i < a.rows(); ++i) {
            const T x = a(i,j) * inv;
            for (int k = j; k < a.cols(); ++k) a(i,k) -= x * a(r,k);
        }
        ++r;
    }
    return r;
}

template <class T>
void square(std::string name, int n) {
    Mat<T> a(n,n), b(n,n);
    legacy::Mat<T> old(n,n);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            a(i,j) = value<T>();
            b(i,j) = value<T>();
            old.set(i,j,a(i,j));
        }
    if (n <= 512) {
        if (simple_rank(a) != a.rank()) std::abort();
        report(name+"-rank",n,n,n,100,median([&] { return simple_rank(a); }),
               median([&] { return a.rank(); }));
    }
    if (n <= 192) {
        report(name+"-pow31",n,n,n,100,median([&] { return old^31; }),
               median([&] { return a.pow(31); }));
        auto v = b.col(0);
        MatrixPower<AddMulOps<T>> powers(a,31);
        report(name+"-apply31",n,n,n,100,median([&] { return a.pow_vec(31,v); }),
               median([&] { return powers.apply(31,v); }));
    }
    if (n >= 128) {
        if (strassen(a,b) != a*b) std::abort();
        report(name+"-strassen",n,n,n,100,median([&] { return a*b; }),
               median([&] { return strassen(a,b); }));
    }
}

template <int N>
void fixed() {
    StaticMatrix<AddMulOps<mint>,N> s;
    Mat<mint> a(N,N);
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) s[i][j] = a(i,j) = value<mint>();
    report("mint-fixed",N,N,N,100,median([&] { return a*a; }),median([&] { return s*s; }));
}

// 表を使わない 64 bit 行 XOR の基準実装。
using Words = std::vector<U64>;
Words xor_product(const Words& a, const Words& b, int n) {
    int w = n/64;
    Words c(n*w);
    for (int i = 0; i < n; ++i)
        for (int k = 0; k < w; ++k)
            for (U64 v = a[i*w+k]; v; v &= v-1) {
                int j = 64*k + __builtin_ctzll(v);
                for (int l = 0; l < w; ++l) c[i*w+l] ^= b[j*w+l];
            }
    return c;
}

int xor_rank(Words a, int n) {
    int w = n/64, r = 0;
    for (int j = 0; j < n; ++j) {
        auto has = [&](int i) { return (a[i*w+j/64] >> (j%64)) & 1; };
        int p = r;
        while (p < n && !has(p)) ++p;
        if (p == n) continue;
        if (p != r) std::swap_ranges(a.begin()+p*w,a.begin()+(p+1)*w,a.begin()+r*w);
        for (int i = r+1; i < n; ++i)
            if (has(i))
                for (int k = j/64; k < w; ++k) a[i*w+k] ^= a[r*w+k];
        ++r;
    }
    return r;
}

void binary(int n, int density) {
    BinaryMatrix a(n,n), b(n,n);
    Words x(n*n/64), y(n*n/64);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            if (int(gen()%100) < density) {
                a(i,j) = true;
                x[(i*n+j)/64] |= U64(1) << (j%64);
            }
            if (gen() & 1) {
                b(i,j) = true;
                y[(i*n+j)/64] |= U64(1) << (j%64);
            }
        }
    if (a.rank() != xor_rank(x,n)) std::abort();
    auto c = a*b;
    auto z = xor_product(x,y,n);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (c.get(i,j) != bool((z[(i*n+j)/64] >> (j%64)) & 1)) std::abort();
    double prod = median([&] { return a*b; });
    if (n <= 512) {
        legacy::Matrix<XorAndOps<unsigned char>> u(n,n), v(n,n);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) {
                u.set(i,j,a.get(i,j));
                v.set(i,j,b.get(i,j));
            }
        report("gf2",n,n,n,density,median([&] { return u*v; }),prod);
    }
    report("gf2-xor",n,n,n,density,median([&] { return xor_product(x,y,n); }),prod);
    report("gf2-rank",n,n,n,density,median([&] { return xor_rank(x,n); }),
           median([&] { return a.rank(); }));
    report("gf2-transpose",n,n,n,density,median([&] {
        BinaryMatrix t(n,n);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) t(j,i) = a.get(i,j);
        return t;
    }),median([&] { return a.transpose(); }));
}

int main() {
    std::cout << "method,n,m,l,density,base_ms,candidate_ms,ratio" << std::endl;
    fixed<2>();
    fixed<3>();
    fixed<4>();
    fixed<8>();
    for (int n : {4,16,64,192,512}) {
        product<int>("int",n,n,n);
        product<double>("double",n,n,n);
        product<mint>("mint",n,n,n);
        product<mint2>("mint2",n,n,n);
    }
    for (int d : {1,10,100}) {
        product<int>("int",123,517,251,d);
        product<double>("double",123,517,251,d);
        product<mint>("mint",123,517,251,d);
    }
    for (int n : {32,128,192,256,512,1024}) {
        square<mint>("mint",n);
        square<double>("double",n);
    }
    for (int n : {64,128,256,512,1024,2048,4096}) binary(n,50);
    binary(1024,1);
    product<double>("double",1024,1024,1024);
    product<mint>("mint",1024,1024,1024);
}
