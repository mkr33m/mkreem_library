#include "Math/Binom.hpp"
#include "Math/LinearRecurrence.hpp"
#include "Math/Matrix.hpp"
#include "Math/zeta_mobius.hpp"
#include "Math/ModInt.hpp"
#include <cassert>
#include <stdexcept>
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

int main() {
    check_recurrence<M>(384);
    check_recurrence<StaticModInt<12289>>(512);
    // 1, 2, 3 素数で符号付きの積を復元する経路を、2 冪の前後で直接展開と比較。
    for (int mod : {7, 10000, 1000000000}) {
        ModInt::set_mod(mod);
        check_recurrence<ModInt>(780);
        check_recurrence<ModInt>(1024);
    }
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
