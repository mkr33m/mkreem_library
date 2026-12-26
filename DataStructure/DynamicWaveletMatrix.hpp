#ifndef DynamicWaveletMatrix_HPP
#define DynamicWaveletMatrix_HPP

#include "WaveletMatrix.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace wavelet_detail {

// 内部節点は正の添字、葉は添字のビット反転。0 は空の木。
// 左部分木の長さと 1 の個数を親にまとめ、各段の探索で子の読み出しを 1 回にする。
class DynamicBits {
    using Word = std::uint64_t;
    static constexpr int words = 8;
    static constexpr int capacity = words * 64;
    struct Branch {
        int child[2], split, ones, height;

        // 右へ進むときだけ左部分木を加算し、位置を子の中の添字に直す。
        int descend(bool right, int& i, int& before) const {
            const int mask = -int(right);
            before += ones & mask;
            i -= split & mask;
            return child[right];
        }
    };
    struct Leaf {
        Word data[words]{};
        int length = 0;

        int rank(int i) const {
            // 端がちょうど 512 の場合も最後のワード内で数える。
            if (!i) return 0;
            const int last = (i - 1) >> 6;
            int res = popcount(data[last] << ((-i) & 63));
            for (int j = 0; j < last; ++j) res += popcount(data[j]);
            return res;
        }

        bool test(int i) const { return (data[i >> 6] >> (i & 63)) & 1; }

        void insert(int i, bool b) {
            const int j = i >> 6, s = i & 63;
            for (int k = length >> 6; k > j; --k) data[k] = (data[k] << 1) | (data[k - 1] >> 63);
            const Word mask = (Word(1) << s) - 1;
            data[j] = (data[j] & mask) | ((data[j] & ~mask) << 1) | (Word(b) << s);
            ++length;
        }

        void erase(int i) {
            const int j = i >> 6;
            const Word mask = (Word(1) << (i & 63)) - 1;
            data[j] = (data[j] & mask) | ((data[j] >> 1) & ~mask);
            --length;
            for (int k = j; k < (length >> 6); ++k) {
                data[k] |= data[k + 1] << 63;
                data[k + 1] >>= 1;
            }
        }
    };

    std::vector<Branch> tree_{Branch{}};
    std::vector<Leaf> leaves_;
    int root_ = 0, free_branch_ = 0, free_leaf_ = 0;
    int length_ = 0, ones_ = 0;

    int make_leaf() {
        if (!free_leaf_) {
            leaves_.emplace_back();
            return ~int(leaves_.size() - 1);
        }
        int p = free_leaf_;
        free_leaf_ = leaves_[~p].length;
        leaves_[~p] = Leaf{};
        return p;
    }
    int make_branch() {
        if (!free_branch_) {
            tree_.emplace_back();
            return int(tree_.size()) - 1;
        }
        int p = free_branch_;
        free_branch_ = tree_[p].child[0];
        return p;
    }
    void release(int p) {
        if (p < 0) {
            leaves_[~p].length = free_leaf_;
            free_leaf_ = p;
        } else {
            tree_[p].child[0] = free_branch_;
            free_branch_ = p;
        }
    }

    int height(int p) const { return p < 0 ? 1 : tree_[p].height; }
    int fix(int p) {
        Branch& a = tree_[p];
        a.height = 1 + std::max(height(a.child[0]), height(a.child[1]));
        return p;
    }
    int diff(int p) const {
        return height(tree_[p].child[0]) - height(tree_[p].child[1]);
    }
    int rotate_right(int p) {
        Branch& a = tree_[p];
        const int q = a.child[0];
        Branch& b = tree_[q];
        a.child[0] = b.child[1];
        a.split -= b.split;
        a.ones -= b.ones;
        b.child[1] = fix(p);
        return fix(q);
    }
    int rotate_left(int p) {
        Branch& a = tree_[p];
        const int q = a.child[1];
        Branch& b = tree_[q];
        a.child[1] = b.child[0];
        b.split += a.split;
        b.ones += a.ones;
        b.child[0] = fix(p);
        return fix(q);
    }
    int balance(int p) {
        Branch& a = tree_[p];
        const int d = diff(p);
        if (d > 1) {
            if (diff(a.child[0]) < 0) a.child[0] = rotate_left(a.child[0]);
            return rotate_right(p);
        }
        if (d < -1) {
            if (diff(a.child[1]) > 0) a.child[1] = rotate_right(a.child[1]);
            return rotate_left(p);
        }
        return fix(p);
    }

    template <class Read>
    int build_node(Read& bit, int l, int r, bool same) {
        if (r - l > capacity) {
            const int p = make_branch(), mid = l + (r - l) / 2;
            const int start = ones_;
            const int a = build_node(bit, l, mid, same);
            const int left = ones_ - start;
            const int b = build_node(bit, mid, r, same);
            tree_[p] = {{a, b}, mid - l, left, 0};
            return fix(p);
        }
        const int p = make_leaf();
        Leaf& a = leaves_[~p];
        a.length = r - l;
        if (same) {
            if (bit(l)) {
                std::fill_n(a.data, a.length >> 6, ~Word(0));
                const int rem = a.length & 63;
                if (rem) a.data[a.length >> 6] = (Word(1) << rem) - 1;
                ones_ += a.length;
            }
            return p;
        }
        for (int start = 0; start < a.length; start += 64) {
            Word x = 0;
            const int len = std::min(64, a.length - start);
            for (int j = 0; j < len; ++j) x |= Word(bit(l + start + j)) << j;
            a.data[start >> 6] = x;
            ones_ += popcount(x);
        }
        return p;
    }

    // 挿入中に vector が再確保されることがある。再帰をまたいで参照を保持しない。
    int insert_node(int p, int i, bool b, int& before, bool& changed) {
        if (p < 0) {
            if (leaves_[~p].length < capacity) {
                Leaf& a = leaves_[~p];
                before += a.rank(i);
                a.insert(i, b);
                return p;
            }
            const int r = make_leaf(), q = make_branch();
            Leaf& a = leaves_[~p];
            Leaf& c = leaves_[~r];
            a.length = c.length = capacity / 2;
            std::copy_n(a.data + words / 2, words / 2, c.data);
            std::fill_n(a.data + words / 2, words / 2, Word(0));
            tree_[q] = {{p, r}, capacity / 2, a.rank(capacity / 2), 2};
            changed = true;
            p = q;
        }
        const bool right = i >= tree_[p].split;
        if (right) {
            before += tree_[p].ones;
            i -= tree_[p].split;
        } else {
            ++tree_[p].split;
            tree_[p].ones += b;
        }
        const int child = insert_node(tree_[p].child[right], i, b, before, changed);
        if (!changed) return p;
        tree_[p].child[right] = child;
        return balance(p);
    }

    // 分割直後の併合を避ける。末尾の未使用ビットは常に 0。
    int join_leaves(int p) {
        const int l = tree_[p].child[0], r = tree_[p].child[1];
        Leaf& a = leaves_[~l];
        const Leaf& b = leaves_[~r];
        const int shift = a.length & 63, start = a.length >> 6;
        for (int j = 0; j * 64 < b.length; ++j) {
            a.data[start + j] |= b.data[j] << shift;
            if (shift && start + j + 1 < words) a.data[start + j + 1] |= b.data[j] >> (64 - shift);
        }
        a.length += b.length;
        release(r);
        release(p);
        return l;
    }

    int erase_node(int p, int i, int& before, bool& b, bool& changed) {
        if (p < 0) {
            Leaf& a = leaves_[~p];
            before += a.rank(i);
            b = a.test(i);
            a.erase(i);
            if (a.length) return p;
            changed = true;
            release(p);
            return 0;
        }
        Branch& a = tree_[p];
        const bool right = i >= a.split;
        if (right) {
            before += a.ones;
            i -= a.split;
        }
        const int child = erase_node(a.child[right], i, before, b, changed);
        if (!right) {
            --a.split;
            a.ones -= b;
        }
        if (changed) {
            if (!child) {
                const int other = a.child[!right];
                release(p);
                return other;
            }
            a.child[right] = child;
            return balance(p);
        }
        if (a.height == 2 && a.split + leaves_[~a.child[1]].length <= capacity * 3 / 4) {
            changed = true;
            return join_leaves(p);
        }
        return p;
    }

    void replace_node(int p, int i, bool b, int& before, bool& old) {
        if (p < 0) {
            Leaf& a = leaves_[~p];
            before += a.rank(i);
            old = a.test(i);
            if (old != b) a.data[i >> 6] ^= Word(1) << (i & 63);
            return;
        }
        Branch& a = tree_[p];
        if (i < a.split) {
            replace_node(a.child[0], i, b, before, old);
            a.ones += int(b) - int(old);
        } else {
            before += a.ones;
            replace_node(a.child[1], i - a.split, b, before, old);
        }
    }

    void step(int& p, int& i, int& before) const {
        const Branch& a = tree_[p];
        p = a.descend(i >= a.split, i, before);
    }

    template <class Read>
    void build_bits(int n, bool same, Read bit) {
        tree_.resize(1);
        leaves_.clear();
        free_branch_ = free_leaf_ = 0;
        tree_.reserve(2 * (n / capacity + 1));
        leaves_.reserve(2 * (n / capacity + 1));
        length_ = n;
        ones_ = 0;
        root_ = n ? build_node(bit, 0, n, same) : 0;
    }

public:
    template <class U>
    void build(const std::vector<U>& v, int h, bool same = false) {
        build_bits(int(v.size()), same, [&](int i) { return (v[i] >> h) & 1; });
    }
    template <class U>
    void build_and_partition(std::vector<U>& v, int h, std::vector<U>& ones) {
        ones.resize(v.size());
        // 葉を左から順に埋めながら安定分割する。p, q <= i なので未読の値を壊さない。
        // 両側に書き、採用しなかった側は次回上書きする。
        int p = 0, q = 0;
        build_bits(int(v.size()), false, [&](int i) {
            const U x = v[i];
            const int b = (x >> h) & 1;
            v[p] = ones[q] = x;
            p += 1 - b;
            q += b;
            return b;
        });
        std::copy_n(ones.begin(), q, v.begin() + p);
    }
    int zeros() const { return length_ - ones_; }
    bool uniform() const { return !ones_ || ones_ == length_; }

    template <bool GetBit>
    std::pair<int, bool> prefix(int i) const {
        if (uniform()) return {ones_ ? i : 0, GetBit && ones_ != 0};
        int p = root_, before = 0;
        while (p > 0) step(p, i, before);
        const Leaf& a = leaves_[~p];
        return {before + a.rank(i), GetBit && a.test(i)};
    }
    int rank(int i) const { return prefix<false>(i).first; }

    // 共通の経路をまとめて降り、分岐後は独立な左右の読み出しを重ねる。
    std::pair<int, int> ranks(int l, int r) const {
        if (uniform()) return {ones_ ? l : 0, ones_ ? r : 0};
        if (!l) return {0, r == length_ ? ones_ : rank(r)};
        if (r == length_) return {rank(l), ones_};
        int p = root_, u = 0;
        while (p > 0) {
            const Branch& a = tree_[p];
            const bool right = l >= a.split;
            // r は半開区間の右端なので、分割点と等しければ左の子で数えられる。
            if (right != (r > a.split)) break;
            r -= a.split & -int(right);
            p = a.descend(right, l, u);
        }
        if (p < 0) {
            const Leaf& a = leaves_[~p];
            return {u + a.rank(l), u + a.rank(r)};
        }
        int q = p, v = u;
        do {
            step(p, l, u);
            step(q, r, v);
        } while (p > 0 && q > 0);
        while (p > 0) step(p, l, u);
        while (q > 0) step(q, r, v);
        return {u + leaves_[~p].rank(l), v + leaves_[~q].rank(r)};
    }
    std::pair<int, bool> replace(int i, bool b) {
        if (!b && !ones_) return {0, false};
        if (b && ones_ == length_) return {i, true};
        int before = 0;
        bool old = false;
        replace_node(root_, i, b, before, old);
        ones_ += int(b) - int(old);
        return {before, old};
    }
    // 書き換えで削除・挿入位置が異なるとき、両方の経路を同時に辿る。
    // 左の子へ進んだ節点だけを記録する。葉数が INT_MAX 以下の AVL 木の高さは 46 未満。
    void move(int& i, int& j, bool b) {
        struct Path {
            int p, pos, sum = 0, count = 0;
            Branch* left[48];
            explicit Path(int root, int index) : p(root), pos(index) {}
            void descend(Branch& a) {
                const bool right = pos >= a.split;
                left[count] = &a;
                count += !right;
                p = a.descend(right, pos, sum);
            }
        };
        // j は削除後の列での挿入位置。元の列では i より後なら 1 つ右を見る。
        Path x(root_, i), y(root_, j + (i < j));
        int parent = 0;
        while (x.p > 0 && y.p > 0) {
            parent = x.p;
            x.descend(tree_[x.p]);
            y.descend(tree_[y.p]);
        }
        while (x.p > 0) {
            parent = x.p;
            x.descend(tree_[x.p]);
        }
        while (y.p > 0) y.descend(tree_[y.p]);
        Leaf& a = leaves_[~x.p];
        Leaf& c = leaves_[~y.p];
        const Branch& z = tree_[parent];
        if (x.p != y.p && (c.length == capacity || a.length == 1 ||
            (z.height == 2 && z.split + leaves_[~z.child[1]].length <= capacity * 3 / 4 + 1))) {
            // 分割・併合・空葉の削除が必要なときだけ平衡化を含む経路を使う。
            auto [u, old] = erase(i);
            i = old ? zeros() + u : i - u;
            const int v = insert(j, b);
            j = b ? zeros() + v : j - v;
            return;
        }
        const bool old = a.test(x.pos);
        const int u = x.sum + a.rank(x.pos);
        const int v = y.sum + c.rank(y.pos) - (i < j && old);
        const int old_zeros = zeros();
        a.erase(x.pos);
        c.insert(y.pos - (x.p == y.p && i < j), b);
        for (int k = 0; k < x.count; ++k) {
            --x.left[k]->split;
            x.left[k]->ones -= old;
        }
        for (int k = 0; k < y.count; ++k) {
            ++y.left[k]->split;
            y.left[k]->ones += b;
        }
        ones_ += int(b) - int(old);
        i = old ? old_zeros + u : i - u;
        j = b ? zeros() + v : j - v;
    }
    int insert(int i, bool b) {
        int before = 0;
        bool changed = false;
        if (!root_) root_ = make_leaf();
        root_ = insert_node(root_, i, b, before, changed);
        ++length_;
        ones_ += b;
        return before;
    }
    std::pair<int, bool> erase(int i) {
        int before = 0;
        bool b = false, changed = false;
        root_ = erase_node(root_, i, before, b, changed);
        --length_;
        ones_ -= b;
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
            const auto [u, v] = a.ranks(l, r);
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
        std::vector<U> cur(n_), ones;
        const U base = n_ ? encode(a[0]) : U(0);
        U varying = 0;
        for (int i = 0; i < n_; ++i) {
            cur[i] = encode(a[i]);
            varying |= cur[i] ^ base;
        }
        int h = width;
        for (auto& layer : layers_) {
            --h;
            const bool same = !((varying >> h) & 1);
            // 下位に変化するビットが残っていなければ、以降の段は順序によらない。
            if (same || !(varying & ((U(1) << h) - 1))) {
                layer.build(cur, h, same);
            } else {
                layer.build_and_partition(cur, h, ones);
            }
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
            if (a.uniform() && b == (a.zeros() == 0)) continue;
            if (i == j) {
                // 共通接頭辞が長いときは木の構造を変えず、各段を 1 回だけ辿る。
                const int z = a.zeros();
                auto [u, old] = a.replace(i, b);
                i = old ? z + u : i - u;
                j = b ? a.zeros() + u : j - u;
                continue;
            }
            a.move(i, j, b);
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
            const auto [u, v] = a.ranks(l, r);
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
            const auto [u, v] = a.ranks(l, r);
            const int first = r - l - (v - u);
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
