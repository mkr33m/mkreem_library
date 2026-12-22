#ifndef WaveletMatrix_HPP
#define WaveletMatrix_HPP

#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <queue>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace wavelet_detail {

inline int width(unsigned long long x) {
    return x ? 64 - __builtin_clzll(x) : 0;
}

inline int popcount(std::uint64_t x) {
#if defined(__POPCNT__) || !defined(__GNUC__) || defined(__clang__)
    return __builtin_popcountll(x);
#else
    // POPCNT が有効でない GCC でも、各 rank で関数呼び出しを発生させない。
    x -= (x >> 1) & 0x5555555555555555ULL;
    x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
    return int((((x + (x >> 4)) & 0x0f0f0f0f0f0f0f0fULL) * 0x0101010101010101ULL) >> 56);
#endif
}

// 各値の元の位置をソートする。大きな整数列では 8 bit ごとの安定な基数ソート。
template <class T>
std::vector<int> sorted_indices(const std::vector<T>& a) {
    std::vector<int> order(a.size());
    std::iota(order.begin(), order.end(), 0);
    if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8) {
        if (a.size() >= 2048) {
            using U = std::make_unsigned_t<T>;
            std::vector<int> buf(a.size());
            int freq[sizeof(T)][256]{};
            for (T v : a) {
                for (unsigned b = 0; b < sizeof(T); ++b) ++freq[b][(U(v) >> (8 * b)) & 255];
            }
            for (unsigned b = 0; b < sizeof(T); ++b) {
                int pos[256], prefix = 0;
                const int flip = std::is_signed_v<T> && b + 1 == sizeof(T) ? 128 : 0;
                bool constant = false;
                for (int j = 0; j < 256; ++j) {
                    pos[j ^ flip] = prefix;
                    const int f = freq[b][j ^ flip];
                    constant |= f == int(a.size());
                    prefix += f;
                }
                if (constant) continue;
                for (int i : order) buf[pos[(U(a[i]) >> (8 * b)) & 255]++] = i;
                order.swap(buf);
            }
            return order;
        }
    }
    std::sort(order.begin(), order.end(), [&](int i, int j) { return a[i] < a[j]; });
    return order;
}

} // namespace wavelet_detail

// 静的列。直接版は整数、圧縮版は < で比較できる値を扱う。
template <class T, bool Compressed = false>
class WaveletMatrix {
    using Key = std::conditional_t<Compressed, unsigned, T>;
    static_assert(std::is_integral_v<Key> && !std::is_same_v<Key, bool> && sizeof(Key) <= 8);
    using U = std::make_unsigned_t<Key>;

    struct Word {
        std::uint64_t bits;
        // ワード先頭の写像先。1 側は段全体の 0 の個数を加算済み。
        int prefix[2];

        int one_position(int i) const {
            return prefix[1] + wavelet_detail::popcount(bits & ((std::uint64_t(1) << (i & 63)) - 1));
        }
    };
    struct Layer {
        std::vector<Word> words;
        int zeros;

        int ones(int i) const { return words[i >> 6].one_position(i) - zeros; }
        bool test(int i) const { return (words[i >> 6].bits >> (i & 63)) & 1; }
        // 選択に依存した分岐をなくし、左右の端点を独立に更新する。
        static int choose(int lo, int hi, bool high) {
            return lo ^ ((lo ^ hi) & -int(high));
        }
        void descend(int& l, int& r, bool high) const {
            const auto next = [&](int i) {
                const Word& w = words[i >> 6];
                // 0 側ではビットを反転し、目的の枝の個数だけを数える。
                const auto masked = (w.bits ^ (std::uint64_t(high) - 1)) & ((std::uint64_t(1) << (i & 63)) - 1);
                return w.prefix[int(high)] + wavelet_detail::popcount(masked);
            };
            l = next(l);
            r = next(r);
        }
    };
    std::vector<Layer> layers_;
    std::vector<int> original_;
    std::vector<T> keys_;
    Key min_{}, max_{};
    U base_ = 0;

    void check(int l, int r) const {
        assert(0 <= l && l <= r && r <= size());
        (void)l;
        (void)r;
    }

    T value(U q) const {
        if constexpr (Compressed) {
            return keys_[q];
        } else {
            const U raw = U(q + base_);
            if constexpr (std::is_signed_v<T>) {
                if (raw > U(std::numeric_limits<T>::max())) return T(-1 - T(U(~raw)));
            }
            return T(raw);
        }
    }

    bool find_key(const T& x, U& q) const {
        if constexpr (Compressed) {
            q = lower_id(x);
            return q < keys_.size() && !(x < keys_[q]);
        } else {
            q = U(U(x) - base_);
            return min_ <= x && x <= max_;
        }
    }

    // 圧縮後や直接版の最大値の次を U で表現する必要がないよう両端を先に処理。
    template <bool Inclusive>
    bool bound(const T& x, U& q, int& answer, int length) const {
        if constexpr (Compressed) {
            q = Inclusive ? upper_id(x) : lower_id(x);
            if (q && q < keys_.size()) return true;
            answer = q ? length : 0;
        } else {
            if (Inclusive ? x < min_ : x <= min_) answer = 0;
            else if (Inclusive ? x >= max_ : x > max_) answer = length;
            else {
                q = U(U(x) - base_ + Inclusive);
                return true;
            }
        }
        return false;
    }

    struct Query {
        int l, r, k;
        U q;
    };

    static void kth_step(Query& s, const Layer& a) {
        const int x = a.ones(s.l), y = a.ones(s.r);
        const int l0 = s.l - x, r0 = s.r - y, cnt = r0 - l0;
        const bool high = s.k >= cnt;
        s.q = U((s.q << 1) | high);
        s.k -= cnt & -int(high);
        s.l = Layer::choose(l0, a.zeros + x, high);
        s.r = Layer::choose(r0, a.zeros + y, high);
    }

    static void count_step(Query& s, const Layer& a, int h) {
        const bool high = (s.q >> h) & 1;
        const int before = s.r - s.l;
        a.descend(s.l, s.r, high);
        s.k += (before - (s.r - s.l)) & -int(high);
    }

    template <bool Inclusive>
    int count_bound(int l, int r, const T& x) const {
        check(l, r);
        Query s{l, r, 0, 0};
        if (bound<Inclusive>(x, s.q, s.k, r - l)) {
            int h = levels();
            for (const Layer& a : layers_) {
                count_step(s, a, --h);
                if (s.l == s.r) break;
            }
        }
        return s.k;
    }

    void locate(int& l, int& r, const T& x) const {
        check(l, r);
        U q;
        if (!find_key(x, q)) {
            r = l;
            return;
        }
        int h = levels();
        for (const Layer& a : layers_) {
            a.descend(l, r, (q >> --h) & 1);
            if (l == r) break;
        }
    }

    template <bool Descending>
    int kth_index(int l, int r, int k) const {
        check(l, r);
        assert(0 <= k && k < r - l);
        Query s{l, r, Descending ? r - l - 1 - k : k, 0};
        for (const Layer& a : layers_) kth_step(s, a);
        return original_[Descending ? s.r - 1 - s.k : s.l + s.k];
    }

    // 複数問を同じ段で進め、独立した rank の読み出しを並行させる。
    enum class Op { Kth, Less, Equal };
    template <Op op, class X, class R>
    std::vector<R> batch(const std::vector<std::tuple<int, int, X>>& queries) const {
        constexpr int block = 256;
        Query work[block];
        int ids[block];
        std::vector<R> out;
        out.reserve(queries.size());
        for (std::size_t start = 0; start < queries.size(); start += block) {
            const int len = int(std::min<std::size_t>(queries.size() - start, block));
            int n = 0;
            for (int i = 0; i < len; ++i) {
                const auto& [l, r, x] = queries[start + i];
                check(l, r);
                if constexpr (op == Op::Kth) {
                    assert(0 <= x && x < r - l);
                    work[n++] = {l, r, x, 0};
                } else {
                    int res = 0;
                    U q = 0;
                    const bool active = op == Op::Less ? bound<false>(x, q, res, r - l) : find_key(x, q);
                    out.push_back(res);
                    if (active) {
                        ids[n] = i;
                        work[n++] = {l, r, 0, q};
                    }
                }
            }
            int h = levels();
            for (const Layer& a : layers_) {
                --h;
                for (int i = 0; i < n; ++i) {
                    Query& s = work[i];
                    if constexpr (op == Op::Kth) kth_step(s, a);
                    else if constexpr (op == Op::Less) count_step(s, a, h);
                    else a.descend(s.l, s.r, (s.q >> h) & 1);
                }
            }
            for (int i = 0; i < n; ++i) {
                const Query& s = work[i];
                if constexpr (op == Op::Kth) out.push_back(value(s.q));
                else out[start + ids[i]] = op == Op::Less ? s.k : s.r - s.l;
            }
        }
        return out;
    }

public:
    WaveletMatrix() = default;
    explicit WaveletMatrix(const std::vector<T>& a) { build(a); }

    void build(const std::vector<T>& a) {
        assert(a.size() <= INT_MAX);
        const int n = int(a.size());
        struct Item { U key; int index; };
        std::vector<Item> cur(n);
        int height = 0;
        if constexpr (Compressed) {
            keys_.clear();
            for (int i : wavelet_detail::sorted_indices(a)) {
                if (keys_.empty() || keys_.back() < a[i]) keys_.push_back(a[i]);
                cur[i] = {U(keys_.size() - 1), i};
            }
            if (n) height = wavelet_detail::width(keys_.size() - 1);
        } else if (n) {
            const auto mm = std::minmax_element(a.begin(), a.end());
            min_ = *mm.first;
            max_ = *mm.second;
            if constexpr (std::is_signed_v<T>) {
                base_ = U(min_);
                height = wavelet_detail::width(U(U(max_) - base_));
            } else {
                // XOR の順序を壊さないよう、共通の上位ビットだけを取り除く。
                height = wavelet_detail::width(min_ ^ max_);
                base_ = height == int(sizeof(U) * 8) ? U(0) : U((min_ >> height) << height);
            }
            for (int i = 0; i < n; ++i) cur[i] = {U(U(a[i]) - base_), i};
        }
        layers_.resize(height);
        std::vector<Item> ones(height ? n : 0);
        for (int d = 0; d < height; ++d) {
            const int h = height - 1 - d;
            Layer& layer = layers_[d];
            layer.words.resize((n >> 6) + 1);
            int p = 0, q = 0;
            for (int j = 0; j <= (n >> 6); ++j) {
                const int start = j * 64, len = std::min(64, n - start);
                const int before = q;
                std::uint64_t bits = 0;
                for (int b = 0; b < len; ++b) {
                    const Item v = cur[start + b];
                    const int high = (v.key >> h) & 1;
                    bits |= std::uint64_t(high) << b;
                    // 0 は読み終えた領域へ書き戻す。分岐を避け、採用しない側は次に上書きする。
                    cur[p] = ones[q] = v;
                    p += 1 - high;
                    q += high;
                }
                layer.words[j] = {bits, {start - before, before}};
            }
            layer.zeros = p;
            for (Word& w : layer.words) w.prefix[1] += p;
            std::copy_n(ones.begin(), q, cur.begin() + p);
        }
        original_.resize(n);
        for (int i = 0; i < n; ++i) original_[i] = cur[i].index;
    }

    int size() const { return int(original_.size()); }
    bool empty() const { return original_.empty(); }
    int levels() const { return int(layers_.size()); }
    std::size_t memory_usage() const {
        std::size_t bytes = layers_.capacity() * sizeof(Layer) + original_.capacity() * sizeof(int)
                            + keys_.capacity() * sizeof(T);
        for (const Layer& a : layers_) bytes += a.words.capacity() * sizeof(Word);
        return bytes;
    }

    // 重み付き版からも利用する各段の写像。d=0 が最上段。
    int alphabet_size() const {
        static_assert(Compressed);
        return int(keys_.size());
    }
    int lower_id(const T& x) const {
        static_assert(Compressed);
        return int(std::lower_bound(keys_.begin(), keys_.end(), x) - keys_.begin());
    }
    int upper_id(const T& x) const {
        static_assert(Compressed);
        return int(std::upper_bound(keys_.begin(), keys_.end(), x) - keys_.begin());
    }
    int zero_count(int d) const { return layers_[d].zeros; }
    bool is_one(int d, int i) const { return layers_[d].test(i); }
    int rank_zero(int d, int i) const { return i - layers_[d].ones(i); }
    std::pair<int, int> split(int d, int l, int r) const {
        return {rank_zero(d, l), rank_zero(d, r)};
    }

    T access(int i) const {
        assert(0 <= i && i < size());
        U q = 0;
        for (const Layer& a : layers_) {
            const bool high = a.test(i);
            const int x = a.ones(i);
            q = U((q << 1) | high);
            i = high ? a.zeros + x : i - x;
        }
        return value(q);
    }
    T operator[](int i) const { return access(i); }
    int count(int l, int r, const T& x) const {
        locate(l, r, x);
        return r - l;
    }
    int rank(int r, const T& x) const { return count(0, r, x); }
    int select(int l, int r, const T& x, int k) const {
        locate(l, r, x);
        return 0 <= k && k < r - l ? original_[l + k] : -1;
    }
    int select(const T& x, int k) const { return select(0, size(), x, k); }
    int count_lt(int l, int r, const T& x) const { return count_bound<false>(l, r, x); }
    int count_le(int l, int r, const T& x) const { return count_bound<true>(l, r, x); }
    int count_gt(int l, int r, const T& x) const { return r - l - count_le(l, r, x); }
    int count_ge(int l, int r, const T& x) const { return r - l - count_lt(l, r, x); }
    int range_freq(int l, int r, const T& hi) const { return count_lt(l, r, hi); }
    int range_freq(int l, int r, const T& lo, const T& hi) const {
        check(l, r);
        if (!(lo < hi) || l == r) return 0;
        // 独立した両端の探索を同時に進める。
        Query a{l, r, 0, 0}, b{l, r, 0, 0};
        if (!bound<false>(lo, a.q, a.k, r - l)) return count_lt(l, r, hi) - a.k;
        if (!bound<false>(hi, b.q, b.k, r - l)) return b.k - count_lt(l, r, lo);
        if (a.q == b.q) return 0;
        int h = levels();
        for (const Layer& layer : layers_) {
            --h;
            count_step(a, layer, h);
            count_step(b, layer, h);
            if (a.l == a.r && b.l == b.r) break;
        }
        return b.k - a.k;
    }

    T kth_smallest(int l, int r, int k) const {
        check(l, r);
        assert(0 <= k && k < r - l);
        Query s{l, r, k, 0};
        for (const Layer& a : layers_) kth_step(s, a);
        return value(s.q);
    }
    T kth_largest(int l, int r, int k) const { return kth_smallest(l, r, r - l - 1 - k); }
    int kth_smallest_index(int l, int r, int k) const { return kth_index<false>(l, r, k); }
    int kth_largest_index(int l, int r, int k) const { return kth_index<true>(l, r, k); }
    T min(int l, int r) const { return kth_smallest(l, r, 0); }
    T max(int l, int r) const { return kth_largest(l, r, 0); }
    T median(int l, int r) const { return kth_smallest(l, r, (r - l - 1) / 2); }

    std::optional<T> prev_value(int l, int r, const T& x) const {
        int k = count_lt(l, r, x);
        if (!k) return std::nullopt;
        return kth_smallest(l, r, k - 1);
    }
    std::optional<T> next_value(int l, int r, const T& x) const {
        int k = count_lt(l, r, x);
        if (k == r - l) return std::nullopt;
        return kth_smallest(l, r, k);
    }
    std::optional<T> floor_value(int l, int r, const T& x) const {
        int k = count_le(l, r, x);
        if (!k) return std::nullopt;
        return kth_smallest(l, r, k - 1);
    }
    std::optional<T> higher_value(int l, int r, const T& x) const {
        int k = count_le(l, r, x);
        if (k == r - l) return std::nullopt;
        return kth_smallest(l, r, k);
    }

    std::vector<T> kth_smallest_batch(const std::vector<std::tuple<int, int, int>>& v) const {
        return batch<Op::Kth, int, T>(v);
    }
    std::vector<int> count_lt_batch(const std::vector<std::tuple<int, int, T>>& v) const {
        return batch<Op::Less, T, int>(v);
    }
    std::vector<int> count_batch(const std::vector<std::tuple<int, int, T>>& v) const {
        return batch<Op::Equal, T, int>(v);
    }

    // 各 a[i] ^ mask 自体を符号なし整数として比較し、その値を返す。
    T kth_xor(int l, int r, int k, T mask) const {
        static_assert(!Compressed && std::is_unsigned_v<T>);
        check(l, r);
        assert(0 <= k && k < r - l);
        U result = base_ ^ mask;
        int h = levels();
        for (const Layer& a : layers_) {
            const int x = a.ones(l), y = a.ones(r);
            const bool flip = (mask >> --h) & 1;
            const int first = flip ? y - x : r - l - (y - x);
            const bool high = (k >= first) ^ flip;
            if (k >= first) k -= first;
            result ^= U(high) << h;
            l = high ? a.zeros + x : l - x;
            r = high ? a.zeros + y : r - y;
        }
        return result;
    }
    T min_xor(int l, int r, T mask) const { return kth_xor(l, r, 0, mask); }
    T max_xor(int l, int r, T mask) const { return kth_xor(l, r, r - l - 1, mask); }
    int count_xor_lt(int l, int r, T x, T mask) const {
        static_assert(!Compressed && std::is_unsigned_v<T>);
        check(l, r);
        int h = levels(), res = 0;
        if (h < int(sizeof(U) * 8)) {
            const U prefix = (base_ ^ mask) >> h;
            if ((x >> h) != prefix) return (x >> h) > prefix ? r - l : 0;
        }
        for (const Layer& a : layers_) {
            const int u = a.ones(l), v = a.ones(r);
            const bool flip = (mask >> --h) & 1, more = (x >> h) & 1;
            if (more) res += flip ? v - u : r - l - (v - u);
            l = (flip ^ more) ? a.zeros + u : l - u;
            r = (flip ^ more) ? a.zeros + v : r - v;
        }
        return res;
    }

    std::vector<std::pair<T, int>> frequencies(int l, int r) const {
        check(l, r);
        std::vector<std::pair<T, int>> res;
        auto visit = [&](auto&& self, int d, int i, int j, U q) -> void {
            if (i == j) return;
            if (d == levels()) {
                res.emplace_back(value(q), j - i);
                return;
            }
            const Layer& a = layers_[d];
            const int u = a.ones(i), v = a.ones(j);
            self(self, d + 1, i - u, j - v, U(q << 1));
            self(self, d + 1, a.zeros + u, a.zeros + v, U((q << 1) | 1));
        };
        visit(visit, 0, l, r, 0);
        return res;
    }

    // 未展開の部分木の要素数は、その中のどの値の出現数に対しても上界。
    std::vector<std::pair<T, int>> top_k(int l, int r, int k) const {
        check(l, r);
        struct Node {
            int i, j, d;
            U low;
            bool operator<(const Node& b) const {
                return j - i == b.j - b.i ? low > b.low : j - i < b.j - b.i;
            }
        };
        std::vector<std::pair<T, int>> res;
        if (l == r || k <= 0) return res;
        std::priority_queue<Node> pq;
        pq.push({l, r, 0, 0});
        while (!pq.empty() && int(res.size()) < k) {
            auto [i, j, d, low] = pq.top();
            pq.pop();
            if (d == levels()) {
                res.emplace_back(value(low), j - i);
                continue;
            }
            const Layer& a = layers_[d];
            const int u = a.ones(i), v = a.ones(j);
            if (j - i != v - u) pq.push({i - u, j - v, d + 1, low});
            if (u != v) pq.push({a.zeros + u, a.zeros + v, d + 1, U(low | (U(1) << (levels() - d - 1)))});
        }
        return res;
    }

    std::vector<std::tuple<T, int, int>> intersect(int l, int r, int s, int t) const {
        check(l, r);
        check(s, t);
        std::vector<std::tuple<T, int, int>> res;
        auto visit = [&](auto&& self, int d, int i, int j, int p, int e, U q) -> void {
            if (i == j || p == e) return;
            if (d == levels()) {
                res.emplace_back(value(q), j - i, e - p);
                return;
            }
            const Layer& a = layers_[d];
            const int u = a.ones(i), v = a.ones(j), x = a.ones(p), y = a.ones(e);
            self(self, d + 1, i - u, j - v, p - x, e - y, U(q << 1));
            self(self, d + 1, a.zeros + u, a.zeros + v, a.zeros + x, a.zeros + y, U((q << 1) | 1));
        };
        visit(visit, 0, l, r, s, t, 0);
        return res;
    }
};

template <class T>
class CompressedWaveletMatrix : public WaveletMatrix<T, true> {
public:
    using WaveletMatrix<T, true>::WaveletMatrix;
};
template <class T> CompressedWaveletMatrix(const std::vector<T>&) -> CompressedWaveletMatrix<T>;

// 前回の出現位置が l 未満なら、区間内での初出。
template <class T>
class RangeDistinct {
    WaveletMatrix<int> previous_;
public:
    RangeDistinct() = default;
    explicit RangeDistinct(const std::vector<T>& a) { build(a); }

    void build(const std::vector<T>& a) {
        assert(a.size() <= INT_MAX);
        std::vector<int> prev(a.size()), id(a.size());
        int groups = 0, last = -1;
        for (int i : wavelet_detail::sorted_indices(a)) {
            if (last < 0 || a[last] < a[i]) ++groups;
            id[i] = groups - 1;
            last = i;
        }
        std::vector<int> pos(groups, -1);
        for (int i = 0; i < int(a.size()); ++i) {
            prev[i] = pos[id[i]];
            pos[id[i]] = i;
        }
        previous_.build(prev);
    }

    int size() const { return previous_.size(); }
    bool empty() const { return previous_.empty(); }
    int count(int l, int r) const { return previous_.count_lt(l, r, l); }
};

#endif // WaveletMatrix_HPP
