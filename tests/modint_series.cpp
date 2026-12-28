#include "Math/BinomPrimeBatch.hpp"
#include "Math/SparseFPSExp.hpp"
#include "verify/modint/yosupo_io.hpp"
#include <atcoder/modint>
#include <string>
#include <cassert>
#include <climits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

using M = ModInt998244353;
using D = ModInt;
using U = unsigned long long;
using Query = std::pair<int, int>;
std::mt19937 rng(809263);

template<class E, class F>
void expect_throw(F f) {
    try {
        f();
        assert(false);
    } catch (const E&) {}
}

// 素数法。実装の inv や一括逆元を使わずに検算する。
U inverse(U x, U p) {
    U y = 1;
    for (U e = p - 2; e; e >>= 1) {
        if (e & 1) y = y * x % p;
        x = x * x % p;
    }
    return y;
}

template<class T>
void check_binom(int limit) {
    const U p = T::mod();
    const BinomPrimeBatch<T> c(limit);
    assert(c.comb({}).empty());
    expect_throw<std::out_of_range>([&] { c.comb({{0, 0}, {-1, 0}}); });
    expect_throw<std::out_of_range>([&] { c.comb({{limit + 1, -1}}); });

    std::vector<U> fact(limit + 1, 1);
    for (int i = 1; i <= limit; ++i) fact[i] = fact[i - 1] * i % p;
    std::vector<Query> q{{0, 0}, {limit, 0}, {limit, limit}, {limit, INT_MIN}, {0, INT_MAX}};
    // 圧縮階乗の各区間の端、8 要素の並列処理の端数、複数ブロックを通る。
    for (int i = 0; i <= 8; ++i) for (int j = -8; j <= 8; ++j) {
        const int n = i * (limit / 8) + j;
        if (0 <= n && n <= limit) q.emplace_back(n, n / 2);
    }
    while (q.size() < 6147) {
        const int n = rng() % (limit + 1);
        q.emplace_back(n, int(rng() % (n + 3)) - 1);
    }
    auto mixed = q;
    for (int j = 0; j < int(mixed.size()); j += 2) mixed[j].second = INT_MAX;
    auto mix = c.comb(mixed);
    const auto normal = c.comb(q);
    for (int j = 0; j < int(mix.size()); ++j) assert(mix[j] == (j % 2 ? normal[j] : T(0)));
    mixed[71] = {-1, -1};
    expect_throw<std::out_of_range>([&] { c.comb(mixed); });
    auto invalid = q;
    invalid[39].first = -1;
    expect_throw<std::out_of_range>([&] { c.comb(invalid); });
    const auto& ans = normal;
    assert(ans.size() == q.size());
    for (std::size_t i = 0; i < q.size(); ++i) {
        const auto [n, k] = q[i];
        const U want = k < 0 || k > n ? 0 : fact[n] * inverse(fact[k] * fact[n - k] % p, p) % p;
        assert(U(ans[i].val()) == want);
    }
    assert(c.comb({{limit, limit}})[0] == 1);
}

template<class T>
void check_exp(int n, const std::vector<std::pair<int, T>>& f) {
    const U p = T::mod();
    const auto g = sparse_fps_exp(n, f);
    assert(int(g.size()) == n);
    // 次数の圧縮や積和の遅延をせず、元の次数で 1 項ずつ g' = f'g を解く。
    std::vector<U> ref(n, 1);
    for (int i = 1; i < n; ++i) {
        U s = 0;
        for (auto [j, a] : f) {
            if (j > i) break;
            s = (s + (U(j) * a.val() % p) * ref[i - j]) % p;
        }
        ref[i] = s * inverse(i, p) % p;
    }
    for (int i = 0; i < n; ++i) assert(U(g[i].val()) == ref[i]);
}

// 低次数に集中させ、16 項処理の端数と 4096 項の境界をまたぐ。
// f_j = (1 - 2^j) / j なら exp(f) の先頭は (1 - 2x)/(1 - x) と一致し、大きな剰余が並ぶ。
template<class T>
void check_low_degree() {
    std::vector<std::pair<int, T>> f;
    for (int j = 1; j <= 17; ++j) {
        f.emplace_back(j, T(1 - (1 << j)) * inverse(j, T::mod()));
        if (j == 10) {
            for (int n = 4095; n <= 4114; ++n) check_exp<T>(n, f);
        }
        check_exp<T>(8193 + j, f);
    }
}

// 近い項が先にそろい、離れた項がブロックの途中から加わる場合。
template<class T>
void check_exp_gaps() {
    for (int d : {1, 4, 5, 8, 9, 10, 13, 14}) {
        std::vector<std::pair<int, T>> f;
        for (int j = 1; j <= d; ++j) f.emplace_back(j, -j);
        f.emplace_back(4096, 3);
        f.emplace_back(4097, -1);
        f.emplace_back(4113, 5);
        check_exp<T>(8210, f);
    }
    for (int n : {1023, 1024, 1025}) {
        check_exp<T>(n, {{1, -1}, {4, 7}, {5, 2}});
        check_exp<T>(n, {{1, 1}, {17, -1}, {1019, 5}});
    }
    // 17 項以上。積和を分ける境界と、近い項が一つもない場合を含める。
    for (int first : {1, 16}) {
        std::vector<std::pair<int, T>> f;
        for (int i = 0; i < 33; ++i) {
            const int j = first + i * 17;
            f.emplace_back(j, -T(inverse(j, T::mod())));
            if (i == 16 || i == 32) check_exp<T>(8239, f);
        }
    }
    for (int d : {15, 16, 17, 4095, 4096, 4097}) {
        check_exp<T>(12311, {{d, 2}, {d + 1, -1}, {d + 16, 5}, {8192, 9}, {8193, -3}});
    }
    // 0 係数と打ち切り外の次数を除いた gcd は 3。圧縮後の長さは 4095, 4096, 4097。
    for (int n : {12285, 12286, 12289}) {
        check_exp<T>(n, {{1, 0}, {3, -1}, {27, 5}, {48, 7}, {INT_MAX, 1}});
    }
    // 単項式、途中の係数の打ち消し、末尾の数項だけに届く場合。
    check_exp<T>(16389, {{4097, -1}});
    check_exp<T>(32770, {{8191, 2}, {16382, -2}, {32769, 7}});
    check_exp<T>(32770, {{16385, 2}, {16387, -2}, {32769, 7}});
}

// 4 要素の組の途中に短い値がある場合、桁境界、ゼロだけの組、バッファの端数を確認。
void check_output() {
    std::vector<M> a{0, 0, 0, 0, 9999999, 10000000, 99999999, 100000000,
                     10000001, 998244352, 10000999, 900000000};
    std::mt19937 random(693);
    for (int i = 0; i < 4096; ++i) a.emplace_back(random());
    for (int tail = 0; tail < 4; ++tail) {
        std::string expected;
        for (M x : a) expected += std::to_string(x.val()) + ' ';
        expected.back() = '\n';
        io::out.write_many(a, ' ');
        assert(std::string(io::out.buf, io::out.pos) == expected);
        io::out.pos = 0;
        a.pop_back();
    }
}

int main() {
    check_output();
    check_low_degree<M>();
    check_exp_gaps<M>();
    check_exp_gaps<StaticModInt<1073741789>>();
    check_low_degree<StaticModInt<1073741789>>();
    expect_throw<std::invalid_argument>([] { (void)BinomPrimeBatch<M>{-1}; });
    expect_throw<std::invalid_argument>([] { (void)BinomPrimeBatch<M>{M::mod()}; });
    check_binom<atcoder::modint998244353>(70000);
    check_exp<atcoder::modint998244353>(5000, {{1, 5}, {7, 8}});
    check_binom<M>(0);
    check_binom<M>(65535);
    check_binom<M>(65536);
    check_binom<M>(65537);
    D::set_mod(500009);
    check_binom<D>(500008);
    D::set_mod(65537);
    const BinomPrimeBatch<D> old(65536);
    D::set_mod(2);
    expect_throw<std::logic_error>([&] { old.comb({{0, 0}}); });
    check_binom<D>(1);
    check_exp<D>(2, {{1, 1}});
    expect_throw<std::invalid_argument>([] { sparse_fps_exp<D>(3, {}); });
    expect_throw<std::invalid_argument>([] { sparse_fps_exp<M>(-1, {}); });
    expect_throw<std::invalid_argument>([] { sparse_fps_exp<M>(2, {{0, 0}}); });
    expect_throw<std::invalid_argument>([] { sparse_fps_exp<M>(0, {{8, 1}, {8, 2}}); });
    expect_throw<std::invalid_argument>([] { sparse_fps_exp<M>(4, {{2, 1}, {1, 1}}); });
    check_exp<M>(0, {});
    check_exp<M>(1, {{1, 9}});
    check_exp<M>(4097, {});
    check_exp<M>(8195, {{1, 0}, {8, -1}, {16, 5}, {24, -7}, {INT_MAX, 1}});
    check_exp<M>(8195, {{16, 3}, {31, 11}, {35, 5}, {4097, 18}});
    check_exp<M>(8194, {{2, 7}, {3, 1}, {15, -1}, {16, 3}});
    // exp(log(1 + x)) = 1 + x。16 項ずつ計算する経路でも打ち消しを確認。
    std::vector<std::pair<int, M>> log1p;
    for (int i = 1; i <= 16; ++i) {
        M x = inverse(i, M::mod());
        log1p.emplace_back(i, i % 2 ? x : -x);
    }
    const auto g = sparse_fps_exp(4097, log1p);
    for (int i = 0; i <= 16; ++i) assert(g[i] == int(i < 2));
    for (int n : {15, 16, 17, 511, 512, 513, 4095, 4096, 4097, 4098, 65536, 65537}) {
        check_exp<M>(n, {{1, -1}, {2, 7}, {5, 2}, {9, -8}, {4096, 3}, {4097, 5}});
    }
    for (int j : {4095, 4096, 4097}) check_exp<M>(16385, {{j, -1}, {j + 1, 5}});
    for (int p : {65537, 100003, 998244353, 1073741789, INT_MAX}) {
        D::set_mod(p);
        check_binom<D>(p == 65537 ? 65536 : 99999);
        check_exp<D>(65537, {{1, -1}, {2, -2}, {8, -9}, {10, -11}, {12, 13}});
        for (int k : {1, 4, 5, 10, 16, 17, 32}) {
            std::vector<std::pair<int, D>> f;
            for (int i = 1; i <= k; ++i) f.emplace_back(i, rng());
            check_exp<D>(8199, f);
        }
    }
}
