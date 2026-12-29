#include "Math/FormalPowerSeries.hpp"
#include <cassert>
#include <climits>
#include <random>
#include <type_traits>

static std::mt19937 rng(90821763);

template<class F>
F product(const F& a, const F& b, int n) {
    F c(n);
    for (int i = 0; i < std::min(n, int(a.size())); ++i)
        for (int j = 0; j < std::min(n - i, int(b.size())); ++j)
            c[i + j] += a[i] * b[j];
    return c;
}

template<class M>
void check_series(int n, bool sparse) {
    using F = FormalPowerSeries<M>;
    static_assert(std::is_same_v<F, FPS<M>>);
    auto random_series = [&](int size) {
        F f(size);
        for (auto& a : f)
            if (!sparse || rng() % 43 == 0) a = rng();
        return f;
    };
    F f = random_series(n + 3), g = random_series(n);
    g[0] = 7;
    if (sparse && n > 4) g[3] = 11, g[n - 1] = 2;
    F a = f;
    a.resize(n);
    assert(f.pre(n) == a);
    assert(f.mul_trunc(g, n) == product(a, g, n));
    F sq = g;
    sq *= sq;
    assert(sq == product(g, g, 2 * n - 1));

    F q(n), one(n);
    one[0] = 1;
    const M inv0 = M(1) / g[0];
    for (int i = 0; i < n; ++i) {
        M z = a[i];
        for (int j = 1; j <= i; ++j) z -= g[j] * q[i - j];
        q[i] = z * inv0;
    }
    assert(f.div(g, n) == q);
    const F ig = g.inv(n);
    assert(int(ig.size()) == n && product(g, ig, n) == one);

    // 微分方程式から各係数を独立に求める。
    g[0] = 0;
    F e(n), l(n);
    e[0] = 1;
    for (int i = 1; i < n; ++i) {
        M x = 0, y = M(i) * g[i];
        for (int j = 1; j <= i; ++j) {
            x += M(j) * g[j] * e[i - j];
            y -= M(j) * l[j] * g[i - j];
        }
        e[i] = x / M(i);
        l[i] = y / M(i);
    }
    assert(g.exp() == e);
    g[0] = 1;
    assert(g.log() == l);
    assert(g.integral().diff() == g);
    F p = one;
    for (int j = 0; j < 7; ++j) p = product(p, g, n);
    assert(g.pow(7) == p);

    const int shift = n >= 5 ? 2 : 0;
    F b = g << shift;
    auto root = product(b, b, n).sqrt();
    assert(root && int(root->size()) == n);
    b.resize(n - shift);
    b.resize(n);
    assert(*root == b || *root == b * M(-1));

    // Horner 法で x + c を代入する。
    const M c = rng();
    F shifted(n);
    for (int i = n - 1; i >= 0; --i) {
        for (int j = n - 1; j > 0; --j)
            shifted[j] = c * shifted[j] + shifted[j - 1];
        shifted[0] = c * shifted[0] + g[i];
    }
    assert(g.taylor_shift(c) == shifted);
    assert(g.eval(c) == shifted[0]);

    F d = random_series(n / 2 + 1), r = random_series(n / 2);
    d.back() = 3;
    if (!r.empty()) r.back() = 4;
    a.back() = 5;
    F h = product(a, d, n + n / 2);
    for (int i = 0; i < int(r.size()); ++i) h[i] += r[i];
    h.resize(h.size() + 2);
    d.push_back(0);
    auto [quot, rem] = h.divmod(d);
    assert(quot == a && rem == r);
    auto [zero, small] = r.divmod(d);
    assert(zero.empty() && small == r);
}

template<class M>
void boundaries() {
    using F = FPS<M>;
    F zero, unit{1}, x{0, 1}, f{2, 3, 4};
    assert(zero.pre(4) == F(4));
    assert(unit.inv(0).empty() && unit.log(0).empty());
    assert(zero.exp(0).empty() && f.pow(0, 0).empty());
    assert(zero.mul_trunc(f, 5) == F(5));
    assert((zero * f).empty() && (f >> 3).empty());
    assert(((f << 4) >> 4) == f);
    assert((f + unit - unit) == f && f * 3 / 3 == f);
    assert((f.diff() == F{3, 8}));
    assert((f.integral() == F{0, 2, M(3) / 2, M(4) / 3}));
    assert((zero.pow(0, 3) == F{1, 0, 0}));
    assert(zero.pow(2, 6) == F(6));
    assert((x << 2).pow(LLONG_MAX, 35) == F(35));
    assert(((x * 3).pow(3, 5) == F{0, 0, 0, 27, 0}));
    F ref(17), base = f;
    ref[0] = 1;
    for (long long k = LLONG_MAX; k; k >>= 1) {
        if (k & 1) ref = product(ref, base, 17);
        base = product(base, base, 17);
    }
    assert(f.pow(LLONG_MAX, 17) == ref);
    assert(!x.sqrt(8));
    auto root = (x << 10).sqrt(8);
    assert(root && *root == F(8));
    M z = 2;
    while (z.pow((M::mod() - 1) / 2) == 1) ++z;
    assert(!F{z}.sqrt(7));
    auto [q, r] = zero.divmod(f);
    assert(q.empty() && r.empty());
    assert(f / x == (F{3, 4}) && f % x == F{2});
    assert((2 - f + 3).eval(2) == 5 - f.eval(2));
    assert(F::product({}) == unit && F::product({f, zero}).empty());
    assert(F::product({F{2}, x, f, F{0}}) == F(4));
    std::vector<F> polys;
    F many{1};
    for (int i = 0; i < 100; ++i) {
        F t(rng() % 12 + 1);
        for (M& v : t) v = rng();
        polys.push_back(t);
        many = product(many, t, int(many.size() + t.size() - 1));
    }
    assert(F::product(std::move(polys)) == many);
}

template<class M>
void check_product() {
    using F = FPS<M>;
    typename F::Product acc;
    F ref{1};
    assert(acc.finish() == ref);
    for (int d : {0, 1, 1, 2, 4, 8, 16, 32, 64, 128, 256, 35, 48, 31, 32, 22, 17, 17, 13, 0}) {
        F a(d + 1, M(-1));
        if (d % 2) for (auto& x : a) x = rng();
        if (d == 48) a.back() = 0;
        ref = product(ref, a, int(ref.size()) + d);
        if (d % 2) acc.push(a);
        else {
            std::vector<std::uint32_t> raw;
            for (auto x : a) raw.push_back(x.val());
            acc.push_reduced(raw.data(), int(raw.size()));
        }
        assert(acc.finish() == ref);
    }
    acc.push(F{0});
    assert(acc.finish() == F(ref.size()));
    acc.push_reduced(nullptr, 0);
    acc.push(F{1, 2});
    assert(acc.finish().empty());
}

template<class M>
void batched_product() {
    using F = FPS<M>;
    typename F::Product acc;
    F ref{1};
    for (int i = 1; i <= 1024; ++i) {
        F f{M(-1), M(-1)};
        if (i > 512) f = F{M(rng()), M(rng())};
        if (i % 2) acc.push(f);
        else {
            std::uint32_t raw[]{std::uint32_t(f[0].val()), std::uint32_t(f[1].val())};
            acc.push_reduced(raw, 2);
        }
        ref = product(ref, f, int(ref.size()) + 1);
        if (i == 31 || i == 32 || i == 33 || i == 127 || i == 128 || i == 129 ||
            i == 255 || i == 256 || i == 257 || i == 512 || i == 1024)
            assert(acc.finish() == ref);
    }
    // 低次の因子をまとめる直前・直後と、途中の finish 後の追加を確かめる。
    for (int d : {2, 4, 8}) {
        typename F::Product batch;
        F expected{1};
        const int block = 256 / d;
        for (int i = 1; i <= 2 * block + 1; ++i) {
            F f(d + 1);
            for (auto& x : f) x = i <= block ? M(-1) : M(rng());
            if (i % 11 == 0) f[d] = 0;
            batch.push(f);
            expected = product(expected, f, int(expected.size()) + d);
            if (i >= block - 1 && (i <= block + 1 || i >= 2 * block - 1)) {
                assert(batch.finish() == expected);
                assert(batch.finish() == expected);
            }
        }
    }
    // 変換済みの片方だけがある場合、両方がある場合、最高次の折り返しを比べる。
    for (auto degrees : {std::vector<int>{64, 64, 64, 64}, {33, 34, 63, 64}, {128, 64, 64},
                         {64, 64, 128}, {1, 3, 1, 1, 7, 1, 6, 1, 1, 1, 5}}) {
        typename F::Product mix;
        F expected{1};
        for (int d : degrees) {
            F f(d + 1);
            for (auto& x : f) x = rng();
            if (d == 34) f.back() = 0;
            expected = product(expected, f, int(expected.size()) + d);
            mix.push(f);
            assert(mix.finish() == expected);
        }
    }
}

int main() {
    batched_product<ModInt998244353>();
    batched_product<ModInt1000000007>();
    batched_product<StaticModInt<257>>();
    batched_product<StaticModInt<167772161>>();
    check_product<ModInt998244353>();
    check_product<ModInt1000000007>();
    check_product<StaticModInt<1004535809>>();
    boundaries<ModInt998244353>();
    boundaries<ModInt1000000007>();
    for (int n : {1, 2, 3, 7, 16, 31, 64, 65, 127, 128, 129, 255, 513, 1025}) {
        check_series<ModInt998244353>(n, false);
        check_series<ModInt998244353>(n, true);
        check_series<ModInt1000000007>(n, false);
    }
    for (int i = 0; i < 80; ++i)
        check_series<ModInt998244353>(1 + rng() % 96, i % 3 == 0);
    using D = DynamicModInt<187>;
    for (int p : {998244353, 1000000007, 998244353}) {
        D::set_mod(p);
        check_product<D>();
        check_series<D>(257, false);
    }
    using T = FPS<StaticModInt<17>>;
    assert((T{4, 4, 1}.sqrt(3) == T{2, 1, 0}));
    for (int v = 1; v < 17; ++v) {
        T b{v, 2, 7};
        auto rt = (b * b).sqrt();
        assert(rt && rt->mul_trunc(*rt, 5) == b * b);
    }
    T a{0, 1, 2, 3, 5, 7};
    assert(a.pow(11, 60) == T::product(std::vector<T>(11, a)).pre(60));
    auto root = (a * a).sqrt(60);
    assert(root && root->mul_trunc(*root, 60) == (a * a).pre(60));
    assert(a.exp(17).log() == a.pre(17));
    assert((T{3, 2, 1}.pow(17, 17) == T{3}.pre(17)));
    using F = FPS<>;
    for (int n : {1024, 1025, 1031, 1032, 2048, 2049, 3073, 4096, 5001, 6145, 8191, 32768}) {
        F a(n), b(n);
        for (auto& x : a) x = rng();
        a[0] = 13;
        for (auto& x : b) x = rng();
        assert(a.inv().mul_trunc(a, n) == F{1}.pre(n));
        assert(b.div(a).mul_trunc(a, n) == b);
        auto t = a.mul_trunc(a, n);
        assert(t.sqrt() == a);
        assert(a.pow(43) == a.pow(42).mul_trunc(a, n));
        assert(a.taylor_shift(-11).taylor_shift(11) == a);
        a[0] = 0;
        assert(a.exp().log() == a);
        auto [q, rem] = (a * b + a.pre(n - 1)).divmod(b);
        assert(q == a && rem == a.pre(n - 1));
    }
    F::Product acc;
    for (int i = 1; i <= 16384; ++i) {
        acc.push(F{1, 1});
        if (i == 8192 || i == 16384) assert(acc.finish() == F({1, 1}).pow(i, i + 1));
    }
    // 微分する入力が短い場合にも、指定精度まで 0 埋めして計算する。
    F unit(97);
    for (auto& x : unit) x = rng();
    unit[0] = 1;
    for (int n : {192, 193, 255, 256, 385, 511, 512}) {
        assert(unit.log(n) == unit.diff().div(unit, n - 1).integral());
        assert(unit.pow(31, n) == (unit.log(n) * 31).exp(n));
    }
    // exp の逆数更新で次に必要な項数が m/2 をまたぐ位置。
    for (int n : {447, 448, 449, 895, 896, 897, 1791, 1792, 1793, 3585}) {
        F f(n);
        for (auto& x : f) x = rng();
        f[0] = 0;
        auto y = f.exp();
        assert(y[0] == 1 && y.diff() == f.diff().mul_trunc(y, n - 1));
        f[0] = 5;
        assert(f.pow(33) == f.pow(32).mul_trunc(f, n));
    }
    // 最後の区間だけ短い入力と、逆数表を上書きする指数関数。
    for (int tail : {0, 1, 2, 3, 4, 5, 6, 7, 8, 255, 256, 510, 511}) {
        F f(1536 + tail);
        for (auto& x : f) x = rng();
        f[0] = 1;
        const int n = 2048;
        assert(f.inv(n).mul_trunc(f, n) == F{1}.pre(n));
        assert(f.log(n) == f.diff().div(f, n - 1).integral());
        assert(f.pow(33, n) == f.pow(32, n).mul_trunc(f, n));
        f[0] = 0;
        auto y = f.exp(n);
        assert(y[0] == 1 && y.diff() == f.diff().mul_trunc(y, n - 1));
    }
    for (int m : {33, 127, 128, 255, 256, 257, 511, 512, 513, 999}) {
        for (int k : {512, 513, 521, 1023, 1024, 1025, 2049, 2411, 8193}) {
            F b(m), q(k), r(m - 1);
            for (auto& v : b) v = rng();
            for (auto& v : q) v = rng();
            for (auto& v : r) v = rng();
            b.back() = 42;
            q.back() = 5;
            r.back() = 7;
            F a = b * q + r;
            a.resize(a.size() + 2);
            b.resize(b.size() + 1);
            assert(a.divmod(b) == std::make_pair(q, r));
        }
    }
    F dense(16385);
    for (auto& x : dense) x = rng();
    dense[0] = 0;
    assert(dense.exp().log() == dense);
    dense[0] = 7;
    F t = dense.pre(258), ref{1};
    for (int k = 1; k <= 17; ++k) {
        ref = product(ref, t, 258);
        assert(t.pow(k) == ref);
    }
    for (int n : {128, 129, 138, 155, 256, 257, 500}) {
        F b = t.inv(n);
        assert(product(b, t, n) == F{1}.pre(n));
        assert(t.div(t, n) == F{1}.pre(n));
    }
}
