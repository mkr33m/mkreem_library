#ifndef DynamicWaveletMatrix_HPP
#define DynamicWaveletMatrix_HPP

#include "WaveletMatrix.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace wavelet_detail {

// 256 bit の葉を持つ AVL 木。挿入・削除と同じ走査で直前の 1 の個数も得る。
class DynamicBits {
    using Word = std::uint64_t;
    static constexpr int words = 4;
    static constexpr int capacity = words * 64;
    struct Node {
        int left = 0, right = 0, length = 0, ones = 0, height = 1;
        Word data[words]{};

        int rank(int i) const {
            int res = 0;
            for (int j = 0; j < (i >> 6); ++j) res += popcount(data[j]);
            if (i & 63) res += popcount(data[i >> 6] & ((Word(1) << (i & 63)) - 1));
            return res;
        }

        bool test(int i) const { return (data[i >> 6] >> (i & 63)) & 1; }

        void insert(int i, bool b) {
            const int j = i >> 6, s = i & 63;
            for (int k = length >> 6; k > j; --k) data[k] = (data[k] << 1) | (data[k - 1] >> 63);
            const Word mask = (Word(1) << s) - 1;
            data[j] = (data[j] & mask) | ((data[j] & ~mask) << 1) | (Word(b) << s);
            ++length;
            ones += b;
        }

        void erase(int i, bool b) {
            const int j = i >> 6;
            const Word mask = (Word(1) << (i & 63)) - 1;
            data[j] = (data[j] & mask) | ((data[j] >> 1) & ~mask);
            --length;
            ones -= b;
            for (int k = j; k < (length >> 6); ++k) {
                data[k] |= data[k + 1] << 63;
                data[k + 1] >>= 1;
            }
        }
    };
    std::vector<Node> nodes_{Node{}};
    int root_ = 0, free_ = 0;

    int make() {
        if (free_ == 0) {
            nodes_.emplace_back();
            return int(nodes_.size()) - 1;
        }
        int p = free_;
        free_ = nodes_[p].left;
        nodes_[p] = Node{};
        return p;
    }
    void release(int p) {
        nodes_[p].left = free_;
        free_ = p;
    }

    int pull(int p) {
        Node& a = nodes_[p];
        const Node& l = nodes_[a.left];
        const Node& r = nodes_[a.right];
        a.length = l.length + r.length;
        a.ones = l.ones + r.ones;
        a.height = 1 + std::max(l.height, r.height);
        return p;
    }
    int diff(int p) const {
        return nodes_[nodes_[p].left].height - nodes_[nodes_[p].right].height;
    }
    int rotate_right(int p) {
        int q = nodes_[p].left;
        nodes_[p].left = nodes_[q].right;
        nodes_[q].right = pull(p);
        return pull(q);
    }
    int rotate_left(int p) {
        int q = nodes_[p].right;
        nodes_[p].right = nodes_[q].left;
        nodes_[q].left = pull(p);
        return pull(q);
    }
    int balance(int p) {
        Node& a = nodes_[p];
        const int d = diff(p);
        if (d > 1) {
            if (diff(a.left) < 0) a.left = rotate_left(a.left);
            return rotate_right(p);
        }
        if (d < -1) {
            if (diff(a.right) > 0) a.right = rotate_right(a.right);
            return rotate_left(p);
        }
        return pull(p);
    }

    template <class U>
    int build_node(const std::vector<U>& v, int h, int l, int r) {
        const int p = make();
        if (r - l > capacity) {
            int mid = l + (r - l) / 2;
            nodes_[p].left = build_node(v, h, l, mid);
            nodes_[p].right = build_node(v, h, mid, r);
            return pull(p);
        }
        Node& a = nodes_[p];
        a.length = r - l;
        for (int i = 0; i < a.length; ++i) {
            const int b = (v[l + i] >> h) & 1;
            a.data[i >> 6] |= Word(b) << (i & 63);
            a.ones += b;
        }
        return p;
    }

    int insert_node(int p, int i, bool b, int& before) {
        if (!nodes_[p].left) {
            if (nodes_[p].length < capacity) {
                before += nodes_[p].rank(i);
                nodes_[p].insert(i, b);
                return p;
            }
            const int l = make(), r = make();
            Node& a = nodes_[p];
            a.left = l;
            a.right = r;
            nodes_[l].length = nodes_[r].length = capacity / 2;
            nodes_[l].ones = a.rank(capacity / 2);
            nodes_[r].ones = a.ones - nodes_[l].ones;
            std::copy_n(a.data, words / 2, nodes_[l].data);
            std::copy_n(a.data + words / 2, words / 2, nodes_[r].data);
        }
        const int l = nodes_[p].left;
        if (i < nodes_[l].length) {
            nodes_[p].left = insert_node(l, i, b, before);
        } else {
            before += nodes_[l].ones;
            nodes_[p].right = insert_node(nodes_[p].right, i - nodes_[l].length, b, before);
        }
        return balance(p);
    }

    void replace_node(int p, int i, bool b, int& before, bool& old) {
        Node& a = nodes_[p];
        if (a.left) {
            const Node& l = nodes_[a.left];
            if (i < l.length) replace_node(a.left, i, b, before, old);
            else {
                before += l.ones;
                replace_node(a.right, i - l.length, b, before, old);
            }
        } else {
            before += a.rank(i);
            old = a.test(i);
            if (old != b) a.data[i >> 6] ^= Word(1) << (i & 63);
        }
        if (old != b) a.ones += int(b) - int(old);
    }

    // 分割直後の併合を避ける。末尾の未使用ビットは常に 0。
    int join_leaves(int p) {
        Node& a = nodes_[p];
        const Node& l = nodes_[a.left];
        const Node& r = nodes_[a.right];
        std::copy_n(l.data, words, a.data);
        const int shift = l.length & 63, start = l.length >> 6;
        for (int j = 0; j * 64 < r.length; ++j) {
            a.data[start + j] |= r.data[j] << shift;
            if (shift && start + j + 1 < words) a.data[start + j + 1] |= r.data[j] >> (64 - shift);
        }
        a.length = l.length + r.length;
        a.ones = l.ones + r.ones;
        release(a.left);
        release(a.right);
        a.left = a.right = 0;
        a.height = 1;
        return p;
    }

    int erase_node(int p, int i, int& before, bool& b) {
        Node& a = nodes_[p];
        if (!a.left) {
            before += a.rank(i);
            b = a.test(i);
            a.erase(i, b);
            if (a.length) return p;
            release(p);
            return 0;
        }
        const Node& l = nodes_[a.left];
        if (i < l.length) a.left = erase_node(a.left, i, before, b);
        else {
            before += l.ones;
            a.right = erase_node(a.right, i - l.length, before, b);
        }
        if (!a.left || !a.right) {
            const int child = a.left + a.right;
            release(p);
            return child;
        }
        if (a.height == 2 && a.length - 1 <= capacity * 3 / 4) return join_leaves(p);
        return balance(p);
    }

public:
    template <class U>
    void build(const std::vector<U>& v, int h) {
        nodes_.resize(1);
        free_ = 0;
        nodes_.reserve(4 * (v.size() / capacity + 1));
        root_ = v.empty() ? 0 : build_node(v, h, 0, int(v.size()));
    }
    int zeros() const { return nodes_[root_].length - nodes_[root_].ones; }

    template <bool GetBit>
    std::pair<int, bool> prefix(int i) const {
        int p = root_, before = 0;
        while (nodes_[p].left) {
            const int l = nodes_[p].left;
            if (i < nodes_[l].length) p = l;
            else {
                before += nodes_[l].ones;
                i -= nodes_[l].length;
                p = nodes_[p].right;
            }
        }
        return {before + nodes_[p].rank(i), GetBit && nodes_[p].test(i)};
    }
    int rank(int i) const {
        const Node& root = nodes_[root_];
        if (!root.ones) return 0;
        if (root.ones == root.length) return i;
        return prefix<false>(i).first;
    }
    std::pair<int, bool> replace(int i, bool b) {
        const Node& root = nodes_[root_];
        if (!b && !root.ones) return {0, false};
        if (b && root.ones == root.length) return {i, true};
        int before = 0;
        bool old = false;
        replace_node(root_, i, b, before, old);
        return {before, old};
    }
    int insert(int i, bool b) {
        int before = 0;
        if (!root_) root_ = make();
        root_ = insert_node(root_, i, b, before);
        return before;
    }
    std::pair<int, bool> erase(int i) {
        int before = 0;
        bool b = false;
        root_ = erase_node(root_, i, before, b);
        return {before, b};
    }
};

} // namespace wavelet_detail

// 座標圧縮なしで型 T の全域を扱い、未知の値をオンラインで挿入できる。
template <class T>
class DynamicWaveletMatrix {
    static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8);
    using U = std::make_unsigned_t<T>;
    static constexpr int width = std::numeric_limits<U>::digits;
    static constexpr U sign = std::is_signed_v<T> ? U(U(1) << (width - 1)) : U(0);
    std::array<wavelet_detail::DynamicBits, width> layers_;
    int n_ = 0;

    static U encode(T x) { return U(x) ^ sign; }
    static T decode(U q) {
        if constexpr (std::is_signed_v<T>) {
            if (q < sign) return T(std::numeric_limits<T>::min() + T(q));
        }
        return T(q ^ sign);
    }
    void check(int l, int r) const {
        assert(0 <= l && l <= r && r <= n_);
        (void)l;
        (void)r;
    }

    template <bool Equal>
    int below(int l, int r, T x) const {
        check(l, r);
        U q = encode(x);
        int h = width, res = 0;
        for (const auto& a : layers_) {
            if (l == r) break;
            const int u = a.rank(l), v = a.rank(r);
            if ((q >> --h) & 1) {
                res += r - l - (v - u);
                l = a.zeros() + u;
                r = a.zeros() + v;
            } else {
                l -= u;
                r -= v;
            }
        }
        return Equal ? res + (r - l) : res;
    }

public:
    DynamicWaveletMatrix() = default;
    explicit DynamicWaveletMatrix(const std::vector<T>& a) { build(a); }

    void build(const std::vector<T>& a) {
        assert(a.size() <= INT_MAX);
        n_ = int(a.size());
        std::vector<U> cur(n_), next(n_);
        for (int i = 0; i < n_; ++i) cur[i] = encode(a[i]);
        int h = width;
        for (auto& layer : layers_) {
            layer.build(cur, --h);
            if (!h) break;
            int pos[2] = {0, layer.zeros()};
            for (U q : cur) next[pos[(q >> h) & 1]++] = q;
            cur.swap(next);
        }
    }
    int size() const { return n_; }
    bool empty() const { return !n_; }

    void insert(int i, T x) {
        assert(0 <= i && i <= n_ && n_ < INT_MAX);
        const U q = encode(x);
        int h = width;
        for (auto& a : layers_) {
            const bool b = (q >> --h) & 1;
            const int u = a.insert(i, b);
            i = b ? a.zeros() + u : i - u;
        }
        ++n_;
    }
    T erase(int i) {
        assert(0 <= i && i < n_);
        U q = 0;
        for (auto& a : layers_) {
            auto [u, b] = a.erase(i);
            q = U((q << 1) | b);
            i = b ? a.zeros() + u : i - u;
        }
        --n_;
        return decode(q);
    }
    void set(int i, T x) {
        assert(0 <= i && i < n_);
        // 削除と挿入を同じ段でまとめる。次段の挿入位置は削除後の列を基準にする。
        int j = i, h = width;
        const U q = encode(x);
        for (auto& a : layers_) {
            const bool b = (q >> --h) & 1;
            if (i == j) {
                // 共通接頭辞が長いときは木の構造を変えず、各段を 1 回だけ辿る。
                const int z = a.zeros();
                auto [u, old] = a.replace(i, b);
                i = old ? z + u : i - u;
                j = b ? a.zeros() + u : j - u;
                continue;
            }
            auto [u, old] = a.erase(i);
            i = old ? a.zeros() + u : i - u;
            const int v = a.insert(j, b);
            j = b ? a.zeros() + v : j - v;
        }
    }
    T access(int i) const {
        assert(0 <= i && i < n_);
        U q = 0;
        for (const auto& a : layers_) {
            const auto [u, b] = a.template prefix<true>(i);
            q = U((q << 1) | b);
            i = b ? a.zeros() + u : i - u;
        }
        return decode(q);
    }
    T operator[](int i) const { return access(i); }
    int count(int l, int r, T x) const {
        check(l, r);
        const U q = encode(x);
        int h = width;
        for (const auto& a : layers_) {
            if (l == r) break;
            const int u = a.rank(l), v = a.rank(r);
            const bool b = (q >> --h) & 1;
            l = b ? a.zeros() + u : l - u;
            r = b ? a.zeros() + v : r - v;
        }
        return r - l;
    }
    int rank(int r, T x) const { return count(0, r, x); }
    int count_lt(int l, int r, T x) const { return below<false>(l, r, x); }
    int count_le(int l, int r, T x) const { return below<true>(l, r, x); }
    int count_gt(int l, int r, T x) const { return r - l - count_le(l, r, x); }
    int count_ge(int l, int r, T x) const { return r - l - count_lt(l, r, x); }
    int range_freq(int l, int r, T lo, T hi) const {
        return lo < hi ? count_lt(l, r, hi) - count_lt(l, r, lo) : 0;
    }
    T kth_smallest(int l, int r, int k) const {
        check(l, r);
        assert(0 <= k && k < r - l);
        U q = 0;
        for (const auto& a : layers_) {
            const int u = a.rank(l), v = a.rank(r), first = r - l - (v - u);
            const bool b = k >= first;
            if (b) k -= first;
            q = U((q << 1) | b);
            l = b ? a.zeros() + u : l - u;
            r = b ? a.zeros() + v : r - v;
        }
        return decode(q);
    }
    T kth_largest(int l, int r, int k) const { return kth_smallest(l, r, r - l - 1 - k); }
    T median(int l, int r) const { return kth_smallest(l, r, (r - l - 1) / 2); }
    std::optional<T> prev_value(int l, int r, T x) const {
        int k = count_lt(l, r, x);
        if (!k) return std::nullopt;
        return kth_smallest(l, r, k - 1);
    }
    std::optional<T> next_value(int l, int r, T x) const {
        int k = count_lt(l, r, x);
        if (k == r - l) return std::nullopt;
        return kth_smallest(l, r, k);
    }
};

#endif // DynamicWaveletMatrix_HPP
