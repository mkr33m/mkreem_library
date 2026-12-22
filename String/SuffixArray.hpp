#ifndef SuffixArray_HPP
#define SuffixArray_HPP

#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdint>
#include <cstring>
#include <numeric>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace internal_suffix_array {

inline int checked_size(std::size_t n) {
    assert(n < INT_MAX);
    return static_cast<int>(n);
}

constexpr int small_limit = 64;

template <class T>
void small_sa(const T* s, int n, int* sa) {
    if (std::equal(s + 1, s + n, s)) {
        for (int i = 0; i < n; ++i) sa[i] = n - 1 - i;
        return;
    }
    std::iota(sa, sa + n, 0);
    if (n <= 16) {
        std::sort(sa, sa + n, [&](int i, int j) {
            if (i == j) return false;
            while (i < n && j < n && s[i] == s[j]) ++i, ++j;
            return j < n && (i == n || s[i] < s[j]);
        });
        return;
    }

    int a[small_limit], b[small_limit], cnt[small_limit];
    int *rank = a, *tmp = b;
    std::sort(sa, sa + n, [&](int i, int j) { return s[i] < s[j]; });
    int classes = 1;
    rank[sa[0]] = 0;
    for (int i = 1; i < n; ++i) {
        classes += s[sa[i - 1]] != s[sa[i]];
        rank[sa[i]] = classes - 1;
    }
    // 前回の SA をずらすと第 2 キー順になる。第 1 キーだけを安定ソートする。
    for (int w = 1; classes < n; w *= 2) {
        std::iota(tmp, tmp + w, n - w);
        int k = w;
        std::fill_n(cnt, classes, 0);
        for (int i = 0; i < n; ++i) {
            ++cnt[rank[i]];
            if (sa[i] >= w) tmp[k++] = sa[i] - w;
        }
        std::partial_sum(cnt, cnt + classes, cnt);
        for (int i = n - 1; i >= 0; --i) sa[--cnt[rank[tmp[i]]]] = tmp[i];
        classes = 1;
        tmp[sa[0]] = 0;
        auto second = [&](int i) { return i + w < n ? rank[i + w] : -1; };
        for (int i = 1; i < n; ++i) {
            int x = sa[i - 1], y = sa[i];
            classes += rank[x] != rank[y] || second(x) != second(y);
            tmp[y] = classes - 1;
        }
        std::swap(rank, tmp);
    }
}

// SA-IS。番兵は配列に含めず、末尾を L 型として最初に挿入する。
template <class T>
void sa_is(const T* s, int n, int upper, int* sa) {
    if (n <= small_limit) {
        small_sa(s, n, sa);
        return;
    }

    std::vector<int> ends(std::size_t(upper) + 1);
    int m = 0;
    bool is_s = false;
    ++ends[s[n - 1]];
    for (int i = n - 2; i >= 0; --i) {
        ++ends[s[i]];
        sa[n - 1 - m] = i + 1;
        m += is_s && s[i] > s[i + 1];
        is_s = s[i] < s[i + 1] || (s[i] == s[i + 1] && is_s);
    }
    if (m == 0 && !is_s) {
        // 全て L 型（単調非増加、全要素一致を含む）。
        for (int i = 0; i < n; ++i) sa[i] = n - 1 - i;
        return;
    }
    std::partial_sum(ends.begin(), ends.end(), ends.begin());
    std::vector<int> lms(sa + n - m, sa + n), buf(ends.size());

    // 次の誘導に使わない位置 v は ~v と記録し、S/L の型配列を省く。
    // 1 回目は LMS だけを負で残し、最終回は全て元の位置に戻す。
    auto induce = [&](bool last) {
        std::fill_n(sa, n, -1);
        std::copy(ends.begin(), ends.end(), buf.begin());
        for (int i = m - 1; i >= 0; --i) sa[--buf[s[lms[i]]]] = lms[i];
        buf[0] = 0;
        std::copy(ends.begin(), ends.end() - 1, buf.begin() + 1);
        sa[buf[s[n - 1]]++] = s[n - 2] < s[n - 1] ? ~(n - 1) : n - 1;
        for (int i = 0; i < n; ++i) {
            int v = sa[i];
            sa[i] = last ? ~v : std::max(0, ~v);
            if (v > 0) {
                int j = v - 1;
                sa[buf[s[j]]++] = j && s[j - 1] < s[j] ? ~j : j;
            }
        }
        std::copy(ends.begin(), ends.end(), buf.begin());
        for (int i = n - 1; i >= 0; --i) {
            int v = sa[i];
            if (last && v < 0) sa[i] = ~v;
            if (v > 0) {
                int j = v - 1;
                sa[--buf[s[j]]] = j && s[j - 1] > s[j] ? ~j : j;
            }
        }
    };

    if (m > 1) {
        induce(false);
        int k = 0;
        for (int i = 0; i < n; ++i) {
            int v = sa[i];
            sa[k] = ~v;
            k += v < 0;
        }
        assert(k == m);

        // LMS 間隔は 2 以上なので、sa の空き領域を長さ・名前の表に使える。
        int* name = sa + m;
        for (int i = 1; i < m; ++i) name[lms[i - 1] / 2] = lms[i] - lms[i - 1];
        name[lms.back() / 2] = -1;
        int id = 0, prev = sa[0], len = name[prev / 2];
        name[prev / 2] = 0;
        for (int i = 1; i < m; ++i) {
            int p = sa[i], d = name[p / 2];
            // 次の LMS 位置の文字も比較する。末尾までの区間は必ず一意。
            if (d < 0 || len != d || !std::equal(s + prev, s + prev + d + 1, s + p)) ++id;
            name[p / 2] = id;
            prev = p;
            len = d;
        }
        if (id + 1 < m) {
            // m + lms[i]/2 <= n-m+i なので後ろから詰めれば上書きしない。
            int* reduced = sa + n - m;
            for (int i = m - 1; i >= 0; --i) reduced[i] = name[lms[i] / 2];
            sa_is(reduced, m, id, sa);
            for (int i = 0; i < m; ++i) sa[i] = lms[sa[i]];
        }
        std::copy_n(sa, m, lms.begin());
    }
    induce(true);
}

template <class T>
std::vector<int> bounded_sa(const T* s, int n, int upper) {
    std::vector<int> sa(n);
    if (n > 1) sa_is(s, n, upper, sa.data());
    return sa;
}

template <class T>
std::vector<int> sequence_sa(const std::vector<T>& s) {
    int n = checked_size(s.size());
    if (n <= 1) return std::vector<int>(n);
    std::vector<int> order;
    if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8) {
        using U = std::make_unsigned_t<T>;
        auto mm = std::minmax_element(s.begin(), s.end());
        U base = static_cast<U>(*mm.first);
        auto key = [&](int i) -> U { return static_cast<U>(s[i]) - base; };
        U width = static_cast<U>(*mm.second) - base;
        if (std::uint64_t(width) <= std::uint64_t(std::max(255, n))) {
            if constexpr (std::is_same_v<T, int> || std::is_same_v<T, unsigned char>) {
                if (!base) return bounded_sa(s.data(), n, static_cast<int>(width));
            }
            std::vector<int> norm(n);
            for (int i = 0; i < n; ++i) norm[i] = static_cast<int>(key(i));
            return bounded_sa(norm.data(), n, static_cast<int>(width));
        }
        if (n >= 1024) {
            order.resize(n);
            std::iota(order.begin(), order.end(), 0);
            std::vector<int> tmp(n);
            for (unsigned bits = 0; width; bits += 8, width >>= 8) {
                int count[256] = {};
                auto digit = [&](int i) { return int((key(i) >> bits) & 255); };
                for (int i = 0; i < n; ++i) ++count[digit(i)];
                std::partial_sum(count, count + 256, count);
                for (int i = n - 1; i >= 0; --i) tmp[--count[digit(order[i])]] = order[i];
                order.swap(tmp);
            }
        }
    }
    if (order.empty()) {
        order.resize(n);
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int i, int j) { return s[i] < s[j]; });
    }
    std::vector<int> norm(n);
    int upper = 0;
    for (int i = 1; i < n; ++i) {
        upper += s[order[i - 1]] < s[order[i]];
        norm[order[i]] = upper;
    }
    if (upper != n - 1) sa_is(norm.data(), n, upper, order.data());
    return order;
}

template <class S>
std::vector<int> build_lcp(const S& s, const std::vector<int>& sa, std::vector<int>& rank) {
    int n = checked_size(s.size());
    assert(sa.size() == s.size());
    rank.assign(n, -1);
    for (int i = 0; i < n; ++i) {
        assert(0 <= sa[i] && sa[i] < n && rank[sa[i]] == -1);
        rank[sa[i]] = i;
    }
    std::vector<int> lcp(n ? n - 1 : 0);
    int h = 0;
    for (int i = 0; i < n; ++i) {
        int p = rank[i];
        if (p == n - 1) {
            h = 0;
            continue;
        }
        int j = sa[p + 1], limit = n - std::max(i, j);
        while (h < limit && s[i + h] == s[j + h]) ++h;
        lcp[p] = h;
        if (h) --h;
    }
    return lcp;
}

template <class S>
auto with_lcp(const S& s, std::vector<int> sa) {
    std::vector<int> rank;
    auto lcp = build_lcp(s, sa, rank);
    return std::make_tuple(std::move(sa), std::move(rank), std::move(lcp));
}

} // namespace internal_suffix_array

inline std::vector<int> suffix_array(std::string_view s) {
    return internal_suffix_array::bounded_sa(reinterpret_cast<const unsigned char*>(s.data()),
                                           internal_suffix_array::checked_size(s.size()), 255);
}

inline std::vector<int> suffix_array(const std::string& s) {
    return suffix_array(std::string_view(s));
}

inline std::vector<int> suffix_array(const char* s) {
    return suffix_array(std::string_view(s));
}

template <class T>
std::vector<int> suffix_array(const std::vector<T>& s) {
    return internal_suffix_array::sequence_sa(s);
}

inline std::vector<int> suffix_array(const std::vector<int>& s, int upper) {
    int n = internal_suffix_array::checked_size(s.size());
    assert(upper >= 0);
    assert(std::all_of(s.begin(), s.end(), [upper](int x) { return 0 <= x && x <= upper; }));
    if (upper > std::max(255, n)) return suffix_array(s);
    return internal_suffix_array::bounded_sa(s.data(), n, upper);
}

inline std::vector<int> lcp_array(std::string_view s, const std::vector<int>& sa) {
    std::vector<int> rank;
    return internal_suffix_array::build_lcp(s, sa, rank);
}

inline std::vector<int> lcp_array(std::string_view s) {
    return lcp_array(s, suffix_array(s));
}

inline std::vector<int> lcp_array(const std::string& s) {
    return lcp_array(std::string_view(s));
}

inline std::vector<int> lcp_array(const char* s) {
    return lcp_array(std::string_view(s));
}

template <class T>
std::vector<int> lcp_array(const std::vector<T>& s, const std::vector<int>& sa) {
    std::vector<int> rank;
    return internal_suffix_array::build_lcp(s, sa, rank);
}

template <class T>
std::vector<int> lcp_array(const std::vector<T>& s) {
    return lcp_array(s, suffix_array(s));
}

inline auto suffix_array_with_lcp(std::string_view s) {
    return internal_suffix_array::with_lcp(s, suffix_array(s));
}

template <class T>
auto suffix_array_with_lcp(const std::vector<T>& s) {
    return internal_suffix_array::with_lcp(s, suffix_array(s));
}

inline auto suffix_array_with_lcp(const std::vector<int>& s, int upper) {
    return internal_suffix_array::with_lcp(s, suffix_array(s, upper));
}

namespace internal_suffix_array {

// 同一ブロックでは右端までの単調スタックを 1 語に圧縮しておく。
// ブロック数 B = floor(n/32) に対し表は最大 26B 要素 (32 ビット int 添字)。
template <bool Maximum = false>
struct BlockRMQ {
    std::vector<std::uint32_t> mask;
    std::vector<std::vector<int>> table;

    static int best(int a, int b) {
        return Maximum ? std::max(a, b) : std::min(a, b);
    }

    void build(const std::vector<int>& a) {
        if (!mask.empty() || a.empty()) return;
        const int n = int(a.size()), blocks = n >> 5;
        mask.resize(n);
        if (blocks) table.emplace_back(blocks);
        std::uint32_t bits = 0;
        for (int i = 0; i < n; ++i) {
            const int base = i & ~31;
            if (i == base) bits = 0;
            while (bits) {
                const int k = 31 - __builtin_clz(bits);
                const int x = a[base + k];
                if (Maximum ? x > a[i] : x < a[i]) break;
                bits ^= std::uint32_t(1) << k;
            }
            bits |= std::uint32_t(1) << (i & 31);
            mask[i] = bits;
            if ((i & 31) == 31) table[0][i >> 5] = a[base + __builtin_ctz(bits)];
        }
        for (int half = 1; 2 * half <= blocks; half *= 2) {
            const int len = blocks - 2 * half + 1;
            std::vector<int> row(len);
            const auto& prev = table.back();
            for (int i = 0; i < len; ++i) row[i] = best(prev[i], prev[i + half]);
            table.push_back(std::move(row));
        }
    }

    int query(const std::vector<int>& a, int l, int r) {
        assert(0 <= l && l < r && r <= int(a.size()));
        if (r == l + 1) return a[l];
        if (mask.empty()) build(a);
        const int x = l >> 5, y = (r - 1) >> 5;
        const auto keep = ~std::uint32_t(0) << (l & 31);
        if (x == y) return a[(l & ~31) + __builtin_ctz(mask[r - 1] & keep)];
        int ans = best(a[(l & ~31) + __builtin_ctz(mask[l | 31] & keep)],
                       a[(y << 5) + __builtin_ctz(mask[r - 1])]);
        const int len = y - x - 1;
        if (len) {
            const int k = 31 - __builtin_clz(static_cast<unsigned>(len));
            ans = best(ans, best(table[k][x + 1], table[k][y - (1 << k)]));
        }
        return ans;
    }
};

} // namespace internal_suffix_array

// 静的な列の索引。sa, rank, lcp_array は構築後に書き換えないこと。
template <class Sequence = std::string>
class SuffixArray {
    using Range = std::pair<int, int>;
    using Pattern = std::conditional_t<std::is_same_v<Sequence, std::string>,
                                       std::string_view, const Sequence&>;
    Sequence text_;
    mutable internal_suffix_array::BlockRMQ<> lcp_min_, pos_min_;
    mutable internal_suffix_array::BlockRMQ<true> pos_max_;
    mutable std::vector<long long> cumulative_;
    mutable std::vector<int> buckets_;
    static constexpr bool bytes = std::is_same_v<Sequence, std::string>
                               || std::is_same_v<Sequence, std::string_view>;

    // 先頭バイト別の SA 境界を初回だけ二分探索。1 文字の検索は以後定数時間。
    void build_buckets() const {
        buckets_.resize(257);
        int start = 0;
        while (start < size()) {
            const int c = static_cast<unsigned char>(text_[sa[start]]);
            const int next = int(std::upper_bound(sa.begin() + start, sa.end(), c, [&](int key, int i) {
                return key < static_cast<unsigned char>(text_[i]);
            }) - sa.begin());
            const int d = next == size() ? 256 : static_cast<unsigned char>(text_[sa[next]]);
            std::fill(buckets_.begin() + c + 1, buckets_.begin() + d + 1, next);
            start = next;
        }
    }

    int common(int a, int b) const {
        if (a > b) std::swap(a, b);
        return lcp_min_.query(lcp_array, a, b);
    }

    // 順位 p の左右で LCP が len 以上の範囲を求める。
    Range expand(int p, int len, int lo, int hi) const {
        int l = p, r = p + 1;
        if (lo < p && lcp_array[p - 1] < len) lo = p;
        if (r < hi && lcp_array[p] < len) hi = r;
        while (lo < l) {
            const int mid = lo + (l - lo) / 2;
            if (common(mid, p) >= len) l = mid;
            else lo = mid + 1;
        }
        while (r < hi) {
            const int mid = r + (hi - r) / 2;
            if (common(p, mid) >= len) r = mid + 1;
            else hi = mid;
        }
        return {l, r};
    }

    // 既知の最長一致位置を基準に二分探索する。直接照合で一致した分だけ h が伸びる。
    template <bool OnlyExistence>
    Range search(Pattern t) const {
        if (t.empty()) return {0, size()};
        int lo = 0, hi = size(), anchor = -1, h = 0;
        if constexpr (bytes) {
            if (size() >= 256) {
                if (buckets_.empty()) build_buckets();
                const int c = static_cast<unsigned char>(t[0]);
                lo = buckets_[c];
                hi = buckets_[c + 1];
                if (lo == hi || t.size() == 1) return {lo, hi};
                h = 1;
            }
        }
        const int prefix = h;
        bool smaller = false;
        while (lo < hi) {
            const int mid = lo + (hi - lo) / 2;
            const int pos = sa[mid];
            // 短い一致は RMQ を引くより先頭から数文字読み直す方が速い。
            if (h >= 8) {
                const int same = common(mid, anchor);
                if (same != h) {
                    if (same < h ? mid < anchor : smaller) lo = mid + 1;
                    else hi = mid;
                    continue;
                }
            } else {
                h = prefix;
            }
            const int limit = int(std::min<std::size_t>(size() - pos, t.size()));
            if constexpr (bytes) {
                while (limit - h >= 32 && std::memcmp(text_.data() + pos + h, t.data() + h, 32) == 0) {
                    h += 32;
                }
            }
            while (h < limit && text_[pos + h] == t[h]) ++h;
            if (std::size_t(h) == t.size()) {
                if constexpr (OnlyExistence) return {mid, mid + 1};
                return expand(mid, h, lo, hi);
            }
            anchor = mid;
            if constexpr (bytes) {
                smaller = h == limit || static_cast<unsigned char>(text_[pos + h])
                                      < static_cast<unsigned char>(t[h]);
            } else {
                smaller = h == limit || text_[pos + h] < t[h];
            }
            if (smaller) lo = mid + 1;
            else hi = mid;
        }
        return {lo, lo};
    }

    std::vector<int> positions(Range x) const {
        return {sa.begin() + x.first, sa.begin() + x.second};
    }

    int first(Range x) const {
        return x.first == x.second ? -1 : pos_min_.query(sa, x.first, x.second);
    }

    int last(Range x) const {
        return x.first == x.second ? -1 : pos_max_.query(sa, x.first, x.second);
    }

    // 一方向に走査し、各右端について左側にある全接尾辞との LCP の和を求める。
    template <class F>
    void accumulate_lcp(bool reverse, F visit) const {
        std::vector<Range> stack;
        long long total = 0;
        for (int k = 1; k < size(); ++k) {
            const int i = reverse ? size() - k - 1 : k;
            const int v = lcp_array[reverse ? i : i - 1];
            int count = 1;
            while (!stack.empty() && stack.back().first >= v) {
                const auto [x, cnt] = stack.back();
                total -= 1LL * x * cnt;
                count += cnt;
                stack.pop_back();
            }
            total += 1LL * v * count;
            stack.emplace_back(v, count);
            visit(sa[i], total);
        }
    }

public:
    std::vector<int> sa, rank, lcp_array;

    explicit SuffixArray(Sequence s) : text_(std::move(s)), sa(suffix_array(text_)),
        lcp_array(internal_suffix_array::build_lcp(text_, sa, rank)) {}

    SuffixArray(Sequence s, int upper) : text_(std::move(s)), sa(suffix_array(text_, upper)),
        lcp_array(internal_suffix_array::build_lcp(text_, sa, rank)) {}

    int size() const { return int(sa.size()); }
    bool empty() const { return sa.empty(); }
    const Sequence& text() const { return text_; }
    int operator[](int k) const { return sa[k]; }
    int rank_of(int i) const { return rank[i]; }
    void build_rmq() const { lcp_min_.build(lcp_array); }

    int lcp(int i, int j) const {
        assert(0 <= i && i <= size() && 0 <= j && j <= size());
        if (i == j) return size() - i;
        if (i == size() || j == size()) return 0;
        return common(rank[i], rank[j]);
    }

    bool suffix_less(int i, int j) const {
        assert(0 <= i && i <= size() && 0 <= j && j <= size());
        return j != size() && (i == size() || rank[i] < rank[j]);
    }

    int lcp(int l, int r, int x, int y) const {
        assert(0 <= l && l <= r && r <= size() && 0 <= x && x <= y && y <= size());
        if (l == r || x == y) return 0;
        return std::min(lcp(l, x), std::min(r - l, y - x));
    }

    bool equal(int l, int r, int x, int y) const {
        assert(0 <= l && l <= r && r <= size() && 0 <= x && x <= y && y <= size());
        return r - l == y - x && (l == r || lcp(l, x) >= r - l);
    }

    bool is_prefix(int l, int r, int x, int y) const {
        assert(0 <= l && l <= r && r <= size() && 0 <= x && x <= y && y <= size());
        return r - l <= y - x && (l == r || lcp(l, x) >= r - l);
    }

    int compare(int l, int r, int x, int y) const {
        const int h = lcp(l, r, x, y);
        if (h == r - l || h == y - x) return int(h < r - l) - int(h < y - x);
        return rank[l] < rank[x] ? -1 : 1;
    }

    bool less(int l, int r, int x, int y) const { return compare(l, r, x, y) < 0; }

    Range equal_range(Pattern t) const { return search<false>(t); }
    Range equal_range(int l, int r) const {
        assert(0 <= l && l <= r && r <= size());
        if (l == r) return {0, size()};
        return expand(rank[l], r - l, 0, size());
    }
    int lower_bound(Pattern t) const { return equal_range(t).first; }
    int lower_bound(int l, int r) const { return equal_range(l, r).first; }
    int upper_bound(Pattern t) const { return equal_range(t).second; }
    int upper_bound(int l, int r) const { return equal_range(l, r).second; }
    bool contains(Pattern t) const {
        auto [a, b] = search<true>(t);
        return a < b;
    }
    bool contains(int l, int r) const {
        assert(0 <= l && l <= r && r <= size());
        (void)l;
        (void)r;
        return !empty();
    }
    int count(Pattern t) const {
        auto [a, b] = equal_range(t);
        return b - a;
    }
    int count(int l, int r) const {
        auto [a, b] = equal_range(l, r);
        return b - a;
    }
    std::vector<int> locate(Pattern t) const { return positions(equal_range(t)); }
    std::vector<int> locate(int l, int r) const { return positions(equal_range(l, r)); }
    int find_first(Pattern t) const { return first(equal_range(t)); }
    int find_first(int l, int r) const { return first(equal_range(l, r)); }
    int find_last(Pattern t) const { return last(equal_range(t)); }
    int find_last(int l, int r) const { return last(equal_range(l, r)); }

    long long count_distinct_substrings() const {
        if (!cumulative_.empty()) return cumulative_.back();
        return size() * (size() + 1LL) / 2 - std::accumulate(lcp_array.begin(), lcp_array.end(), 0LL);
    }

    // 既出の接頭辞を飛ばした各接尾辞の寄与を累積する。
    Range kth_substring(long long k) const {
        if (k < 0 || empty()) return {-1, -1};
        if (cumulative_.empty()) {
            cumulative_.resize(size());
            long long sum = 0;
            for (int i = 0; i < size(); ++i) {
                sum += size() - sa[i] - (i ? lcp_array[i - 1] : 0);
                cumulative_[i] = sum;
            }
        }
        if (k >= cumulative_.back()) return {-1, -1};
        const int i = int(std::upper_bound(cumulative_.begin(), cumulative_.end(), k) - cumulative_.begin());
        return {sa[i], size() - int(cumulative_[i] - k - 1)};
    }

    Range longest_repeated_substring(int k = 2) const {
        assert(k >= 1);
        if (k > size()) return {-1, -1};
        if (k == 1) return {0, size()};
        int longest = 0, start = -1;
        if (k == 2) {
            auto it = std::max_element(lcp_array.begin(), lcp_array.end());
            longest = *it;
            start = sa[it - lcp_array.begin()];
        } else {
            std::vector<int> q(size() - 1);
            int head = 0, tail = 0;
            for (int i = 0; i < size() - 1; ++i) {
                while (head < tail && q[head] <= i - (k - 1)) ++head;
                while (head < tail && lcp_array[q[tail - 1]] >= lcp_array[i]) --tail;
                q[tail++] = i;
                if (i >= k - 2 && lcp_array[q[head]] > longest) {
                    longest = lcp_array[q[head]];
                    start = sa[i - (k - 2)];
                }
            }
        }
        return longest ? Range{start, start + longest} : Range{-1, -1};
    }

    std::vector<int> shortest_unique_substrings() const {
        std::vector<int> ans(size());
        for (int i = 0; i < size(); ++i) {
            const int h = std::max(i ? lcp_array[i - 1] : 0, i + 1 < size() ? lcp_array[i] : 0);
            ans[sa[i]] = h < size() - sa[i] ? h + 1 : -1;
        }
        return ans;
    }

    std::vector<int> distinct_substrings_by_length() const {
        std::vector<int> ans(sa.size() + 1, 0);
        for (int h : lcp_array) ++ans[h + 1];
        int duplicates = size() ? size() - 1 : 0;
        for (int len = 1; len <= size(); ++len) {
            duplicates -= ans[len];
            ans[len] = size() - len + 1 - duplicates;
        }
        return ans;
    }

    template <class Sum = long long>
    Sum lcp_sum() const {
        Sum ans = 0;
        accumulate_lcp(false, [&](int, long long v) { ans += v; });
        return ans;
    }

    std::vector<long long> lcp_sums() const {
        std::vector<long long> ans(size());
        for (int i = 0; i < size(); ++i) ans[i] = size() - i;
        auto add = [&](int i, long long v) { ans[i] += v; };
        accumulate_lcp(false, add);
        accumulate_lcp(true, add);
        return ans;
    }

    // 同じ接頭辞を共有する極大な SA 区間を子から親の順に列挙する (根を除く)。
    template <class F>
    void for_each_lcp_interval(F visit) const {
        std::vector<Range> stack;
        for (int i = 1; i <= size(); ++i) {
            int left = i - 1;
            const int h = i == size() ? 0 : lcp_array[i - 1];
            while (!stack.empty() && stack.back().second > h) {
                left = stack.back().first;
                visit(left, i, stack.back().second);
                stack.pop_back();
            }
            if (h && (stack.empty() || stack.back().second != h))
                stack.emplace_back(left, h);
        }
    }

    struct Node {
        int parent, depth, l, r, suffix;
    };

    // 根は 0、親は必ず子より先。接尾辞の終端は内部頂点にも置ける。
    std::vector<Node> suffix_tree() const {
        assert(size() <= INT_MAX / 2);
        std::vector<Node> nodes;
        nodes.push_back({-1, 0, 0, size(), -1});
        std::vector<int> head(size(), -1);
        std::vector<Node> intervals;
        for_each_lcp_interval([&](int l, int r, int h) {
            intervals.push_back({head[l], h, l, r, -1});
            head[l] = int(intervals.size()) - 1;
        });
        nodes.reserve(sa.size() + 1 + intervals.size());
        int p = 0;
        for (int i = 0; i < size(); ++i) {
            while (nodes[p].r == i) p = nodes[p].parent;
            for (int j = head[i]; j >= 0; j = intervals[j].parent) {
                nodes.push_back(intervals[j]);
                nodes.back().parent = p;
                p = int(nodes.size()) - 1;
            }
            const int depth = size() - sa[i];
            if (nodes[p].depth == depth) nodes[p].suffix = sa[i];
            else nodes.push_back({p, depth, i, i + 1, sa[i]});
        }
        return nodes;
    }
};

SuffixArray(const char*) -> SuffixArray<std::string>;

namespace internal_suffix_array {

// 一致した長さの分だけ負けた側の候補を一括で捨てる。
template <bool Maximum>
int rotation(std::string_view s) {
    const std::size_t n = s.size();
    assert(n <= INT_MAX);
    std::size_t i = 0, j = 1, k = 0;
    while (i < n && j < n && k < n) {
        const auto a = static_cast<unsigned char>(s[i + k < n ? i + k : i + k - n]);
        const auto b = static_cast<unsigned char>(s[j + k < n ? j + k : j + k - n]);
        if (a == b) {
            ++k;
            continue;
        }
        if (Maximum ? a < b : a > b) {
            i += k + 1;
            if (i == j) ++i;
        } else {
            j += k + 1;
            if (i == j) ++j;
        }
        k = 0;
    }
    return int(std::min(i, j));
}

} // namespace internal_suffix_array

inline int min_rotation(std::string_view s) {
    return internal_suffix_array::rotation<false>(s);
}

inline int max_rotation(std::string_view s) {
    return internal_suffix_array::rotation<true>(s);
}

// 長さ n の巡回シフトが同じものは、開始位置の昇順に並べる。
inline std::vector<int> cyclic_shift_order(std::string_view s) {
    if (s.empty()) return {};
    assert(s.size() <= INT_MAX / 2);
    const int n = int(s.size());
    std::vector<int> order(n);
    for (int i = 1; i < n; ++i) {
        int j = order[i - 1];
        while (j && s[i] != s[j]) j = order[j - 1];
        order[i] = j + (s[i] == s[j]);
    }
    int period = n - order.back();
    if (n % period) period = n;
    std::string doubled(s.substr(0, period));
    doubled += doubled;
    const auto indices = suffix_array(doubled);
    int k = 0;
    for (int i : indices) {
        if (i < period) {
            for (int j = i; j < n; j += period) order[k++] = j;
        }
    }
    return order;
}

#endif // SuffixArray_HPP
