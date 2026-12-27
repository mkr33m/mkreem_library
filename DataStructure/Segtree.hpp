#ifndef Segtree_HPP
#define Segtree_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "../Others/Monoid.hpp"

template <typename S, auto op, auto e>
struct Segtree {
private:
    using Index = unsigned int;
    int siz;
    Index N; // 配列の長さ以上の最小の 2 冪
    std::vector<S> seg;

    static int checked_size(std::size_t n) {
        // 2*N が Index に収まり、添字・戻り値が int に収まる範囲。
        constexpr Index limit = Index(1) << (std::numeric_limits<int>::digits - 1);
        if (n > limit) throw std::length_error("Segtree: invalid size");
        return static_cast<int>(n);
    }

    static Index ceil_pow2(Index n) {
        Index res = 1;
        while (res < n) res <<= 1;
        return res;
    }

    // x != 0
    static int trailing_zeros(Index x) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(MKREEM_SEGTREE_PORTABLE)
        return __builtin_ctz(x);
#else
        int k = 0;
        while (!(x & 255)) { x >>= 8; k += 8; }
        if (!(x & 15)) { x >>= 4; k += 4; }
        if (!(x & 3)) { x >>= 2; k += 2; }
        if (!(x & 1)) ++k;
        return k;
#endif
    }

    // x != 0
    static int floor_log2(Index x) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(MKREEM_SEGTREE_PORTABLE)
        return std::numeric_limits<Index>::digits - 1 - __builtin_clz(x);
#else
        int k = 0;
        while (x >>= 1) ++k;
        return k;
#endif
    }

    // 左端から幅 2^k の区間を取るとき、開始位置は L をその幅で切り上げた位置。
    // 右端からなら R を切り下げた位置で終わる。mask は未回収部分の長さ。
    S fold_right(Index L, Index mask) const {
        S acc = seg[L >> trailing_zeros(mask)];
        const Index base = L - 1;
        while ((mask &= mask - 1) != 0)
            acc = op(std::move(acc), seg[(base >> trailing_zeros(mask)) + 1]);
        return acc;
    }
    S fold_left(Index base, Index mask) const {
        S acc = seg[(base >> trailing_zeros(mask)) - 1];
        while ((mask &= mask - 1) != 0)
            acc = op(seg[(base >> trailing_zeros(mask)) - 1], std::move(acc));
        return acc;
    }

    // 葉は実データと、最後の要素を更新するときに必要な兄弟まで確保する。
    // 空列では根を確保し、N == 1 では根と葉を兼ねる。
    Index storage_size() const {
        const Index end = N + siz;
        return end + (end & 1);
    }

    void build() {
        // 単位元で埋めた末尾を飛ばし、実データを含むノードだけ構築する。
        Index first = N, last = N + siz;
        while (first > 1) {
            first >>= 1;
            const Index end = last >> 1;
            for (Index i = first; i < end; ++i) {
                seg[i] = op(seg[i << 1], seg[(i << 1) | 1]);
            }
            if (last & 1) seg[end] = seg[last - 1];
            last = (last + 1) >> 1;
        }
    }

    void assign_leaf(Index i, S value) {
        if constexpr (std::is_scalar_v<S>) {
            // スカラーは更新値を保持して 2 段ずつ上がる。整数なら 2 段ごとに
            // 値の変化を調べる。変わらなければそれより上の再計算は不要。
            seg[i] = value;
            auto step = [&] {
                value = (i & 1) ? op(seg[i ^ 1], value) : op(value, seg[i ^ 1]);
                i >>= 1;
            };
            while (i >= 4) {
                step();
                seg[i] = value;
                step();
                if constexpr (std::is_integral_v<S>) {
                    if (value == seg[i]) return;
                }
                seg[i] = value;
            }
            if (i > 1) {
                step();
                seg[1] = value;
            }
        } else {
            // 構造体などでは左右の分岐を避けるため、連続する 2 要素を使う。
            seg[i] = std::move(value);
            while (i > 1) {
                i >>= 1;
                seg[i] = op(seg[i << 1], seg[(i << 1) | 1]);
            }
        }
    }

public:
    Segtree() : Segtree(0) {}
    Segtree(int siz) : siz(checked_size(static_cast<std::size_t>(siz))),
        N(ceil_pow2(this->siz)), seg(storage_size(), e()) {}
    Segtree(const std::vector<S>& vec) : siz(checked_size(vec.size())),
        N(ceil_pow2(siz)) {
        const S identity = e();
        const Index capacity = storage_size();
        seg.reserve(capacity);
        seg.resize(N, identity);
        seg.insert(seg.end(), vec.begin(), vec.end());
        seg.resize(capacity, identity);
        build();
    }

    // i 番目の葉を直接生成する。大きな集約値の中間配列は作らない。
    template<class Init, std::enable_if_t<std::is_invocable_r_v<S, Init&, int>, int> = 0>
    Segtree(std::size_t n, Init init) : siz(checked_size(n)), N(ceil_pow2(siz)) {
        const S identity = e();
        const Index capacity = storage_size();
        seg.reserve(capacity);
        seg.resize(N, identity);
        for (int i = 0; i < siz; ++i) seg.push_back(init(i));
        seg.resize(capacity, identity);
        build();
    }

    int size() const { return siz; }
    bool empty() const { return siz == 0; }
    void clear() { std::fill(seg.begin(), seg.end(), e()); }

    S get(int i) const {
        assert(0 <= i && i < siz);
        return seg[N + i];
    }
    void set(int i, S s) {
        assert(0 <= i && i < siz);
        // LCM は上位の節点で初めて桁あふれすることがある。
        // 例外時だけ元の葉から経路を再計算し、部分的な書き換えを残さない。
        if constexpr (std::is_integral_v<S> && !std::is_same_v<S, bool>) {
            using L = monoid::Lcm<S>;
            if constexpr (std::is_same_v<Segtree, Segtree<S, L::op, L::e>>) {
                const S old = seg[N + i];
                try {
                    assign_leaf(N + i, s);
                } catch (const std::overflow_error&) {
                    assign_leaf(N + i, old);
                    throw;
                }
                return;
            }
        }
        assign_leaf(N + i, std::move(s));
    }
    void add(int i, S s) {
        assert(0 <= i && i < siz);
        set(i, op(seg[N + i], std::move(s)));
    }

    S prod(int l, int r) const { // [l,r)
        assert(0 <= l && l <= r && r <= siz);
        if (l == r) return e();
        if (r == l + 1) return seg[N + l];
        const Index L = N + l, R = N + r;
        if (l == 0) {
            if (r == siz) return seg[1];
            return fold_left(R, r);
        }
        if (r == siz) {
            // [l, N) の分解を、実際の末尾を含むノードで打ち切る。
            // l-1 と siz-1 の最上位の相違ビットが最後に使う高さになる。
            const int k = floor_log2((l - 1) ^ (siz - 1));
            return fold_right(L, (N - l) & ((Index(2) << k) - 1));
        }
        // 両端の葉の最小共通祖先で区間を二分し、左右それぞれ端から回収する。
        const int h = floor_log2(L ^ (R - 1));
        const Index width = Index(1) << h;
        if (R - L == 2 * width) return seg[L >> (h + 1)];
        const Index mid = (R - 1) & -width;
        S left = fold_right(L, mid - L);
        S right = fold_left(R, R - mid);
        return op(std::move(left), std::move(right));
    }
    S all_prod() const { return seg[1]; }

    /**
     * @brief f(prod(L,r))=true となる最大の r を返す
     */
    template <class F>
    int max_right(int L, F f) const {
        assert(0 <= L && L <= siz);
        assert(f(e()));
        if (L == siz) return siz;
        // [L, N) を構成する部分木を左から順に調べ、初めて偽になる木だけ下る。
        const Index base = N + L - 1;
        S sm = e();
        for (Index mask = N - L; mask; mask &= mask - 1) {
            Index l = (base >> trailing_zeros(mask)) + 1;
            S next = op(sm, seg[l]);
            if (!f(next)) {
                while (l < N) {
                    l <<= 1;
                    next = op(sm, seg[l]);
                    const bool ok = static_cast<bool>(f(next));
                    if (ok) sm = std::move(next);
                    l += ok;
                }
                return static_cast<int>(l - N);
            }
            sm = std::move(next);
        }
        return siz;
    }
    template <auto f>
    int max_right(int L) const { return max_right(L, f); }

    /**
     * @brief f(prod(l,R))=true となる最小の l を返す
     */
    template <class F>
    int min_left(int R, F f) const {
        assert(0 <= R && R <= siz);
        assert(f(e()));
        if (R == 0) return 0;
        // [0, R) を右から調べる。非可換でも積の順序を崩さない。
        const Index base = N + R;
        S sm = e();
        for (Index mask = R; mask; mask &= mask - 1) {
            Index r = (base >> trailing_zeros(mask)) - 1;
            S next = op(seg[r], sm);
            if (!f(next)) {
                while (r < N) {
                    r = (r << 1) | 1;
                    next = op(seg[r], sm);
                    const bool ok = static_cast<bool>(f(next));
                    if (ok) sm = std::move(next);
                    r -= ok;
                }
                return static_cast<int>(r - N + 1);
            }
            sm = std::move(next);
        }
        return 0;
    }
    template <auto f>
    int min_left(int R) const { return min_left(R, f); }
};

// M::S, M::op, M::e を定義した任意のモノイドで使える。
template<class M> using MonoidSegtree = Segtree<typename M::S, M::op, M::e>;
template<class T> using MinSegtree = MonoidSegtree<monoid::Min<T>>;
template<class T> using MaxSegtree = MonoidSegtree<monoid::Max<T>>;
template<class T> using SumSegtree = MonoidSegtree<monoid::Sum<T>>;
template<class T> using ProductSegtree = MonoidSegtree<monoid::Product<T>>;
template<class T> using GcdSegtree = MonoidSegtree<monoid::Gcd<T>>;
template<class T> using LcmSegtree = MonoidSegtree<monoid::Lcm<T>>;
template<class T> using AndSegtree = MonoidSegtree<monoid::BitAnd<T>>;
template<class T> using OrSegtree = MonoidSegtree<monoid::BitOr<T>>;
template<class T> using XorSegtree = MonoidSegtree<monoid::BitXor<T>>;
template<class T> using AffineSegtree = MonoidSegtree<monoid::Affine<T>>;

namespace segtree_detail {
// set と初期構築で同じ方法で値を葉に変換する。長さだけ渡す場合は全て単位元。
template<class T, class M>
struct LeafSegtree : MonoidSegtree<M> {
    using Base = MonoidSegtree<M>;
    using Base::Base;
    using Base::set;

    template<class V>
    explicit LeafSegtree(const std::vector<V>& a)
        : Base(a.size(), [&](int i) { return M::leaf(a[i], i); }) {}

    void set(int i, T value) { Base::set(i, M::leaf(std::move(value), i)); }
};
} // namespace segtree_detail

template<class T, class Count = int>
using MinCountSegtree = segtree_detail::LeafSegtree<T, monoid::MinCount<T, Count>>;
template<class T, class Count = int>
using MaxCountSegtree = segtree_detail::LeafSegtree<T, monoid::MaxCount<T, Count>>;
template<class T> using ArgminSegtree = segtree_detail::LeafSegtree<T, monoid::Argmin<T>>;
template<class T> using ArgmaxSegtree = segtree_detail::LeafSegtree<T, monoid::Argmax<T>>;
template<class T, bool AllowEmpty = false>
using MaxSubarraySegtree = segtree_detail::LeafSegtree<T, monoid::MaxSubarray<T, AllowEmpty>>;

#endif // Segtree_HPP
