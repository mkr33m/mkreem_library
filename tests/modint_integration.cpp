#include "Math/Binom.hpp"
#include "Math/LinearRecurrence.hpp"
#include "Math/Matrix.hpp"
#include "Math/zeta_mobius.hpp"
#include "Math/ModInt.hpp"
#include <cassert>
#include <stdexcept>
#include <type_traits>
#include <vector>

using M = ModInt998244353;
static_assert(matrix_detail::is_static_mint<M> && matrix_detail::is_dynamic_mint<ModInt>);
static_assert(zeta_detail::is_mint<M> && !zeta_detail::is_mint<ModInt>);
static_assert(recurrence_detail::ntt_limit<M>() == (1 << 23));
static_assert(recurrence_detail::mint<ModInt> && !recurrence_detail::ntt_limit<ModInt>());

template<class T>
void check_recurrence(int d) {
    std::vector<T> a(d), c(d);
    for (int i = 0; i < d; ++i) {
        a[i] = i * 9176 - 333;
        c[i] = i * i - 98765;
    }
    const LinearRecurrence<T> seq(a, c);
    for (int i = d; i < 3 * d; ++i) {
        T x = 0;
        for (int j = 0; j < d; ++j) x += a[i - j - 1] * c[j];
        a.push_back(x);
    }
    assert(seq.nth(3 * d - 1) == a.back());
    assert(seq.terms(0, a.size()) == a);
    const auto w = seq.coefficients(3 * d - 1);
    T x = 0;
    for (int i = 0; i < d; ++i) x += w[i] * a[i];
    assert(x == a.back());
}

// modint に似ていても、積の復元時に int に縮む型や複合代入のない型は
// 一般の環として扱う。行列にも必要な演算子を持つ場合だけ高速経路に入る。
template<class Int, bool Compound>
struct Residue {
    using mint = Residue;
    static constexpr int mod() { return 1000000; }
    int x;
    Residue(Int v = 0) : x(int(v % mod() + mod()) % mod()) {}
    int val() const { return x; }
    static Residue raw(int v) { return v; }
    Residue inv() const;
    Residue pow(long long) const;
    Residue operator-() const { return -x; }
    friend Residue operator+(Residue a, Residue b) { return a.x + b.x; }
    friend Residue operator-(Residue a, Residue b) { return a.x - b.x; }
    friend Residue operator*(Residue a, Residue b) { return int(1LL * a.x * b.x % mod()); }
    template<bool Enable = Compound, std::enable_if_t<Enable, int> = 0>
    Residue& operator+=(Residue y) { return *this = *this + y; }
    template<bool Enable = Compound, std::enable_if_t<Enable, int> = 0>
    Residue& operator*=(Residue y) { return *this = *this * y; }
};

template<class T>
void check_restore() {
    // 最初の積に 2^32 が現れる。int に切り詰めると 0 になってしまう。
    constexpr int d = 770;
    std::vector<T> a(d), c(d);
    a[0] = 65536;
    c.back() = -65536;
    assert(linear_recurrence(a, c, 2 * d).val() == (1LL << 48) % T::mod());
}

void check_generic_ring() {
    using Basic = Residue<long long, false>;
    using Narrow = Residue<int, true>;
    using Wide = Residue<long long, true>;
    static_assert(!recurrence_detail::mint<Basic> && !matrix_detail::is_static_mint<Basic>);
    static_assert(!recurrence_detail::mint<Narrow> && recurrence_detail::mint<Wide>);
    assert(linear_recurrence<Basic>({0, 1}, {1, 1}, 12).val() == 144);
    check_restore<Narrow>();
    check_restore<Wide>();
}

int main() {
    check_generic_ring();
    check_recurrence<M>(384);
    check_recurrence<StaticModInt<12289>>(512);
    // 1, 2, 3 素数で符号付きの積を復元する経路を、2 冪の前後で直接展開と比較。
    for (int mod : {7, 10000, 1000000000}) {
        ModInt::set_mod(mod);
        check_recurrence<ModInt>(780);
        check_recurrence<ModInt>(1024);
    }
    // 各レーンに最大値を繰り返し加え、先頭のずれと末尾の端数も照合する。
    for (int mod : {1, 65536, 65537, 1000000007, 1073741824, 2147483647}) {
        ModInt::set_mod(mod);
        const std::vector<ModInt> hi(524, -1);
        for (int n = 120; n <= 520; ++n)
            assert(recurrence_detail::dot(hi.data() + 1, hi.data() + 3, n) == ModInt(n));
    }
    ModInt::set_mod(1000000000);
    assert(BinomMod<M>(24).comb(24, 12) == 2704156);

    Mat<M> a(32, 32);
    for (int i = 0; i < 32; ++i)
        for (int j = 0; j <= i; ++j) a(i, j) = i == j ? 1 : -i - j;
    assert(a.det() == 1);
    assert(a * *a.inv() == Mat<M>::identity(32));
    try {
        (void)Mat<ModInt>{{1}}.det();
        assert(false);
    } catch (const std::domain_error&) {}

    std::vector<M> v(1024);
    for (int i = 0; i < 1024; ++i) v[i] = i * 987 - 123456;
    const auto orig = v;
    subset_zeta_transform(v);
    assert(v[3] == orig[0] + orig[1] + orig[2] + orig[3]);
    subset_mobius_transform(v);
    assert(v == orig);
}
