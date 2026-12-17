#ifndef Segtree_HPP
#define Segtree_HPP

#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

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
        while (!(x & 1)) { x >>= 1; ++k; }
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

    static bool is_pow2(Index x) {
        return (x & (x - 1)) == 0; // x != 0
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
        if constexpr (std::is_trivially_copyable_v<S> && sizeof(S) <= 2 * sizeof(void*)) {
            // 更新値をレジスタで親へ伝搬し、兄弟ノードだけを読み込む。
            seg[i] = value;
            while (i > 1) {
                value = (i & 1) ? op(seg[i ^ 1], value) : op(value, seg[i ^ 1]);
                i >>= 1;
                seg[i] = value;
            }
        } else {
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
        N(ceil_pow2(this->siz)), seg(std::size_t(2) * N, e()) {}
    Segtree(const std::vector<S>& vec) : siz(checked_size(vec.size())),
        N(ceil_pow2(siz)) {
        const S identity = e();
        seg.reserve(std::size_t(2) * N);
        seg.resize(N, identity);
        seg.insert(seg.end(), vec.begin(), vec.end());
        seg.resize(std::size_t(2) * N, identity);
        build();
    }

    int size() const { return siz; }
    bool empty() const { return siz == 0; }

    S get(int i) const {
        assert(0 <= i && i < siz);
        return seg[N + i];
    }
    void set(int i, S s) {
        assert(0 <= i && i < siz);
        assign_leaf(N + i, std::move(s));
    }
    void add(int i, S s) {
        assert(0 <= i && i < siz);
        const Index k = N + i;
        assign_leaf(k, op(seg[k], std::move(s)));
    }

    S prod(int l, int r) const { // [l,r)
        assert(0 <= l && l <= r && r <= siz);
        if (l == r) return e();
        if (l == 0 && r == siz) return seg[1];
        if (r == l + 1) return seg[N + l];

        const Index L = N + l, R = N + r;
        // 両端の最小共通祖先を境界で二分する。
        // 各側の長さの立っているビットが、回収すべきノードに対応する。
        const int h = floor_log2(L ^ (R - 1));
        const Index mid = ((R - 1) >> h) << h;
        Index a = mid - L, b = R - mid;
        if (a == b && a == (Index(1) << h)) return seg[L >> (h + 1)];

        int k = trailing_zeros(a);
        S left = seg[L >> k];
        while ((a &= a - 1) != 0) {
            k = trailing_zeros(a);
            left = op(std::move(left), seg[(mid - a) >> k]);
        }
        k = trailing_zeros(b);
        S right = seg[(R >> k) - 1];
        while ((b &= b - 1) != 0) {
            k = trailing_zeros(b);
            right = op(seg[((mid + b) >> k) - 1], std::move(right));
        }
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
        Index l = N + L;
        S sm = e();
        do {
            l >>= trailing_zeros(l);
            S next = op(sm, seg[l]);
            if (!f(next)) {
                while (l < N) {
                    l <<= 1;
                    next = op(sm, seg[l]);
                    if (f(next)) {
                        sm = std::move(next);
                        ++l;
                    }
                }
                return static_cast<int>(l - N);
            }
            sm = std::move(next);
            ++l;
        } while (!is_pow2(l));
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
        Index r = N + R;
        S sm = e();
        do {
            r = (r >> trailing_zeros(r)) - 1;
            if (r == 0) r = 1; // R == N のときは根を回収する。
            S next = op(seg[r], sm);
            if (!f(next)) {
                while (r < N) {
                    r = (r << 1) | 1;
                    next = op(seg[r], sm);
                    if (f(next)) {
                        sm = std::move(next);
                        --r;
                    }
                }
                return static_cast<int>(r - N + 1);
            }
            sm = std::move(next);
        } while (!is_pow2(r));
        return 0;
    }
    template <auto f>
    int min_left(int R) const { return min_left(R, f); }
};

#endif // Segtree_HPP
