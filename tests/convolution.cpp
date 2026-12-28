#include "Math/convolution.hpp"
#include "Math/ModInt.hpp"
#include <atcoder/convolution>
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

using std::vector;
using ll = long long;
using wide = __int128_t;
static std::mt19937_64 rng(123456789);

template<class T>
vector<T> values(int n) {
    vector<T> a(n);
    for (auto& x : a) x = static_cast<T>(rng());
    if (n > 0) a[0] = std::numeric_limits<T>::max();
    if (n > 1) a[1] = std::numeric_limits<T>::min();
    return a;
}

// mod = 0 の場合は入力の積和も 128 bit に収まるデータに限る。
template<class T>
vector<T> naive(const vector<T>& a, const vector<T>& b, int mod) {
    if (a.empty() || b.empty()) return {};
    vector<wide> c(a.size() + b.size() - 1);
    for (std::size_t i = 0; i < a.size(); ++i) {
        const wide x = mod ? wide(a[i]) % mod : wide(a[i]);
        for (std::size_t j = 0; j < b.size(); ++j) {
            c[i + j] += x * wide(b[j]);
        }
    }
    if (mod) {
        for (auto& v : c) v = (v % mod + mod) % mod;
    } else {
        for (auto v : c) assert(LLONG_MIN <= v && v <= LLONG_MAX);
    }
    return vector<T>(c.begin(), c.end());
}

template<int Mod, class T = int>
void check_mod(int n, int m) {
    const auto a = values<T>(n), b = values<T>(m);
    const auto expected = naive(a, b, Mod);
    assert(::convolution<Mod>(a, b) == expected);
    assert(::convolution<Mod>(b, a) == expected);
    if (n == m) assert(::convolution<Mod>(a, a) == naive(a, a, Mod));
    if constexpr (Mod == 998244353) assert(::convolution(a, b) == expected);
}

template<int Mod>
void check_mint(int n, int m) {
    using mint = atcoder::static_modint<Mod>;
    const auto a = values<ll>(n), b = values<ll>(m), c = naive(a, b, Mod);
    const vector<mint> x(a.begin(), a.end()), y(b.begin(), b.end()), expected(c.begin(), c.end());
    assert(::convolution(x, y) == expected);
    assert(::convolution<Mod>(x, y) == expected);
    assert(::convolution<mint>(vector<mint>(x), vector<mint>(y)) == expected);
    using M = StaticModInt<Mod>;
    const vector<M> u(a.begin(), a.end()), v(b.begin(), b.end()), result(c.begin(), c.end());
    assert(::convolution(u, v) == result);
    assert(::convolution<Mod>(u, v) == result);
    if constexpr (Mod == 998244353) assert(atcoder::convolution(x, y) == expected);
}

template<int Mod>
void check_move(int n, int m) {
    auto a = values<unsigned>(n), b = values<unsigned>(m);
    const auto expected = naive(a, b, Mod);
    auto product = &::convolution<Mod, unsigned>;
    assert(product(a, b) == expected);
    const auto square = naive(a, a, Mod);
    a.reserve(2048);
    b.reserve(2048);
    auto x = a;
    x.reserve(2048);
    assert(::convolution<Mod>(std::move(a), std::move(b)) == expected);
    assert(::convolution<Mod>(std::move(x), std::move(x)) == square);
}

template<unsigned Mod>
void check_workspace() {
    ConvolutionWorkspace<Mod> w(2, 1);
    w.a()[0] = 3;
    w.a()[1] = 5;
    w.b()[0] = 7;
    try {
        w.reset(SIZE_MAX, 2);
        assert(false);
    } catch (const std::length_error&) {}
    // 長さの検査で失敗しても設定と入力は変わらない。
    assert(w.a().size() == 2 && w.b().size() == 1);
    auto t = w.multiply();
    assert(t.size() == 2 && t[0] == 21 % Mod && t[1] == 35 % Mod);

    // 領域の拡張・再利用と、片側だけが変換長の半分を超える場合を含む。
    const std::pair<int, int> sizes[] = {
        {0, 0}, {0, 7}, {9, 0}, {1, 1}, {1, 33}, {32, 33}, {33, 33}, {64, 64},
        {128, 128}, {127, 130}, {513, 512}, {512, 513}, {513, 513}, {97, 2051},
        {1024, 1024}, {512, 512}, {477, 499}, {129, 81}, {7, 3}
    };
    for (auto [n, m] : sizes) {
        w.reset(n, m);
        for (bool reduced : {false, true}) {
            auto a = values<unsigned>(n), b = values<unsigned>(m);
            if (reduced) {
                for (auto& x : a) x %= Mod;
                for (auto& x : b) x %= Mod;
            }
            assert(w.a().size() == a.size() && w.b().size() == b.size());
            std::copy(a.begin(), a.end(), w.a().begin());
            std::copy(b.begin(), b.end(), w.b().begin());
            auto* first = w.a().data();
            auto c = reduced ? w.multiply_reduced() : w.multiply();
            const auto expected = naive(a, b, Mod);
            assert(c.size() == expected.size() && (expected.empty() || c.data() == first));
            assert(std::equal(c.begin(), c.end(), expected.begin(), expected.end()));
        }
    }
}

void check_runtime() {
    using mint = atcoder::dynamic_modint<13>;
    const auto a = values<ll>(321), b = values<ll>(197);
    const auto u = values<unsigned long long>(129);
    assert(::convolution_mod(a, {}, 7).empty());
    for (int mod : {1, 2, 123456, 998244353, 1000000007, INT_MAX, 998244353}) {
        const auto c = naive(a, b, mod);
        assert(::convolution_mod(a, b, mod) == c);
        assert(::convolution_mod(u, u, mod) == naive(u, u, mod));
        ModInt::set_mod(mod);
        assert(::convolution(vector<ModInt>(a.begin(), a.end()), vector<ModInt>(b.begin(), b.end()))
               == vector<ModInt>(c.begin(), c.end()));
        mint::set_mod(mod);
        const vector<mint> x(a.begin(), a.end()), y(b.begin(), b.end());
        assert(::convolution(x, y) == vector<mint>(c.begin(), c.end()));
    }
    for (int mod : {0, -1, INT_MIN}) {
        try {
            (void)::convolution_mod(a, b, mod);
            assert(false);
        } catch (const std::invalid_argument&) {}
    }
}

// 大きい変換長を O(n) で照合。INT_MAX を法とする正規化後の積和は 64 bit を超える。
template<int Mod>
void check_large() {
    constexpr int n = (1 << 15) + 1;
    const vector<int> a(n, -1), b(n, -2);
    const auto c = ::convolution<Mod>(a, b);
    assert(c.size() == 2 * n - 1);
    for (int i = 0; i < 2 * n - 1; ++i) {
        assert(c[i] == 2 * (i < n ? i + 1 : 2 * n - 1 - i));
    }
}

// 変換の段数の偶奇を変えながら根の表を拡張・再利用する。右辺が全て 1 なら
// 32 bit 全域の入力でも区間和で各係数を独立に確認できる。
template<unsigned Mod>
void check_roots() {
    for (int n : {256, 8192, 16384, 32768, 512, 256}) {
        const auto a = values<unsigned>(n);
        const vector<unsigned> b(n, 1);
        const auto c = ::convolution<Mod>(a, b);
        assert(int(c.size()) == 2 * n - 1);
        ll sum = 0;
        for (int i = 0; i < 2 * n - 1; ++i) {
            if (i < n) sum += a[i];
            else sum -= a[i - n];
            assert(c[i] == sum % Mod);
        }
    }
}

void check_exact() {
    // 係数の符号が既知なら [0,P) または (-P,0]。ちょうど P に達すると次の法が必要。
    for (ll mod : {469762049LL, 469762049LL * 754974721}) {
        for (ll v : {mod / 2, mod / 2 + 1, mod - 1, mod, mod + 1}) {
            for (ll sign : {-1LL, 1LL}) {
                vector<ll> a(130), b(129);
                a[0] = v * sign;
                b[128] = -1;
                assert(::convolution_ll(a, b) == naive(a, b, 0));
                a.back() = -sign;
                assert(::convolution_ll(a, b) == naive(a, b, 0));
            }
        }
    }
    for (ll d : {0LL, 100LL, 100000LL}) {
        vector<ll> a(193, -d), b(193, d);
        assert(::convolution_ll(a, b) == naive(a, b, 0));
    }
    assert(::convolution_ll({}, {1}).empty());
    assert(::convolution_ll({LLONG_MIN, LLONG_MAX}, {1}) == vector<ll>({LLONG_MIN, LLONG_MAX}));
    for (int n : {1, 2, 61, 129, 510, 1025}) {
        vector<ll> a(n), b(n);
        for (auto& x : a) x = ll(rng() % 100000001) - 50000000;
        for (auto& x : b) x = ll(rng() % 100000001) - 50000000;
        assert(::convolution_ll(a, b) == naive(a, b, 0));
        assert(::convolution_ll(a, a) == naive(a, a, 0));

        // b=(1-x)Σ(-x)^j。途中で 2*LLONG_MAX が現れても最終結果は収まる。
        a.assign(n, LLONG_MAX);
        b[0] = 1;
        for (int i = 1; i < n; ++i) b[i] = (i & 1) ? -2 : 2;
        b.push_back((n & 1) ? -1 : 1);
        assert(::convolution_ll(a, b) == naive(a, b, 0));
        a = values<ll>(n);
        b.assign(n, 0);
        b.back() = 1;
        assert(::convolution_ll(a, b) == naive(a, b, 0));
    }
}

int main() {
    check_roots<65537>();
    check_roots<998244353>();
    for (int n : {0, 1, 2, 7, 59, 60, 61, 64, 65, 128, 129, 511, 512, 513}) {
        check_mod<998244353>(n, n);
        check_mod<1000000007, ll>(n, n);
    }
    for (int i = 0; i < 50; ++i) {
        const int n = rng() % 401, m = rng() % 401;
        check_mod<998244353, unsigned>(n, m);
        check_mod<2147483647, unsigned long long>(n, m);
    }
    check_mod<1>(173, 217);
    check_mod<10000, unsigned>(197, 251);
    check_mod<1000000007, unsigned>(197, 251);
    check_mod<998244353>(157, 368);
    check_mod<998244353>(129, 8192);
    // 8 項の直接積を使う変換長。自己積・末尾の分離・両入力の上半分も確認する。
    // 8 分割の初段で 32 bit 全域を直接読む。表を拡張した後に小さい変換でも使う。
    for (int n : {128, 512, 128}) {
        check_mod<998244353, unsigned>(n, n);
        check_mod<998244353, unsigned>(n, n - 1);
        check_mod<998244353, unsigned>(n - 1, n - 2);
        check_mod<1000000007, unsigned>(n, n);
        check_mod<167772161, unsigned>(n, n);
    }
    check_mod<998244353>(1025, 1025);
    check_mod<998244353>(1357, 667);
    check_mod<998244353>(1800, 1800);
    check_mod<1000000007, unsigned>(1345, 1030);
    // 0 列、1・2・3 素数、正規化が必要な列、SIMD の端数。
    for (unsigned limit : {0u, 30u, 10000u, 1000000006u, UINT_MAX}) {
        vector<unsigned> a(1379), b(1257);
        for (auto& v : a) v = rng() % (1ULL + limit);
        for (auto& v : b) v = rng() % (1ULL + limit);
        a.front() = b.back() = limit;
        assert(::convolution<1000000007>(a, b) == naive(a, b, 1000000007));
        assert(::convolution<1000000007>(a, a) == naive(a, a, 1000000007));
    }
    check_mod<1073741823, unsigned>(1339, 1238);
    check_mod<2>(182, 293);
    check_mod<257>(128, 129);
    check_mod<257>(129, 129);
    check_mod<1073741825>(407, 407);  // 合成数でも Mod-1 は大きな 2 冪の倍数
    check_mod<1811939329>(350, 675);
    check_mod<998244353, unsigned long long>(3, 16384);
    check_mod<998244353, ll>(69, 8192);
    check_mint<998244353>(0, 9);
    check_mint<998244353>(149, 364);
    check_mint<1000000007>(211, 311);
    check_move<998244353>(512, 512);
    check_move<998244353>(256, 256);
    check_move<998244353>(255, 233);
    check_move<998244353>(477, 499);
    check_move<998244353>(0, 75);
    check_move<998244353>(513, 493);
    check_move<998244353>(493, 513);
    check_move<998244353>(262, 259);
    check_move<167772161>(128, 121);
    check_move<1000000007>(512, 512);
    check_runtime();
    check_large<998244353>();
    check_large<INT_MAX>();
    check_exact();
    check_workspace<998244353>();
    check_workspace<1000000007>();
    check_workspace<1>();
}
