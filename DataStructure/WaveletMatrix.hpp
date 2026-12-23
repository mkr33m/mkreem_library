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
#if defined(__AVX2__)
#include <immintrin.h>
#endif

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

// ソート済み整数列の上位ビットで探索範囲を狭める。重複や偏りがあっても最悪 O(log n)。
template <class T>
class BucketIndex {
    static constexpr bool integer = std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8;
    std::vector<int> offsets_;
    int shift_ = 0;

    static std::uint64_t distance_from(T x, T base) {
        return std::uint64_t(x) - std::uint64_t(base);
    }

public:
    void build(const std::vector<T>& a) {
        if constexpr (integer) {
            offsets_.clear();
            if (a.size() < 256) return;
            const int w = width(distance_from(a.back(), a.front()));
            const int bits = std::min({w, 16, width(a.size()) - 2});
            shift_ = w - bits;
            const int n = int(a.size());
            offsets_.resize((1 << bits) + 1);
            int next = 0;
            for (int i = 0; i < n; ++i) {
                const int b = int(distance_from(a[i], a.front()) >> shift_);
                while (next <= b) offsets_[next++] = i;
            }
            std::fill(offsets_.begin() + next, offsets_.end(), n);
        }
    }
    std::size_t memory_usage() const { return offsets_.capacity() * sizeof(int); }

    template <bool Upper>
    int find(const std::vector<T>& a, const T& x) const {
        int lo = 0, hi = int(a.size());
        if constexpr (integer) {
            if (!offsets_.empty()) {
                if (x < a.front()) return 0;
                if (a.back() < x) return hi;
                const int b = int(distance_from(x, a.front()) >> shift_);
                lo = offsets_[b];
                hi = offsets_[b + 1];
                if (hi - lo <= 8) {
                    int i = lo;
                    for (; lo < hi; ++lo) i += Upper ? !(x < a[lo]) : a[lo] < x;
                    return i;
                }
            }
        }
        if constexpr (Upper) return int(std::upper_bound(a.begin() + lo, a.begin() + hi, x) - a.begin());
        else return int(std::lower_bound(a.begin() + lo, a.begin() + hi, x) - a.begin());
    }
};

#if defined(__AVX2__)
// mask の立った位置を元の順序で詰めるための、8 要素分の置換表。
inline constexpr auto shuffle_indices = [] {
    struct Table { std::uint64_t lane[256]{}; } table;
    for (int m = 0; m < 256; ++m) {
        int shift = 0;
        for (int i = 0; i < 8; ++i) {
            if ((m >> i) & 1) {
                table.lane[m] |= std::uint64_t(i) << shift;
                shift += 8;
            }
        }
    }
    return table;
}();

inline __m256i permutation(int mask) {
    const auto* p = reinterpret_cast<const __m128i*>(&shuffle_indices.lane[mask]);
    return _mm256_cvtepu8_epi32(_mm_loadl_epi64(p));
}
#endif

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
    std::stable_sort(order.begin(), order.end(), [&](int i, int j) { return a[i] < a[j]; });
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
    wavelet_detail::BucketIndex<T> bounds_;
    // 圧縮版で各値の最下段の範囲を記録。頻度が低い値は元の添字だけで検索できる。
    std::vector<std::pair<int, int>> leaves_;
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

    bool locate_leaf(int& l, int& r, U q) const {
        if (leaves_.empty()) return false;
        const auto [first, last] = leaves_[q];
        if (last - first > 64) return false;
        if (last - first == 1) {
            const int pos = original_[first];
            r = first + int(l <= pos && pos < r);
            l = first;
        } else {
            const auto begin = original_.begin();
            const auto it = std::lower_bound(begin + first, begin + last, l);
            l = int(it - begin);
            r = int(std::lower_bound(it, begin + last, r) - begin);
        }
        return true;
    }

    void locate(int& l, int& r, const T& x) const {
        check(l, r);
        U q;
        if (!find_key(x, q)) {
            r = l;
            return;
        }
        if constexpr (Compressed) {
            if (locate_leaf(l, r, q)) return;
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

#if defined(__AVX2__)
    // 件数が多い場合だけ、現在の段の rank を一時展開して 8 問をまとめて進める。
    std::vector<T> wide_kth(const std::vector<std::tuple<int, int, int>>& queries) const {
        static constexpr auto zeros = [] {
            struct Table { int count[256][8]{}; } t;
            for (int b = 0; b < 256; ++b) {
                int n = 0;
                for (int j = 0; j < 8; ++j) {
                    n += 1 - ((b >> j) & 1);
                    t.count[b][j] = n;
                }
            }
            return t;
        }();
        struct Pack { __m256i l, r, k, result; };
        std::vector<Pack> work((queries.size() + 7) / 8);
        for (std::size_t i = 0; i < work.size(); ++i) {
            int left[8]{}, right[8]{}, order[8]{};
            for (int j = 0; j < 8 && 8 * i + j < queries.size(); ++j) {
                const auto& [l, r, k] = queries[8 * i + j];
                check(l, r);
                assert(0 <= k && k < r - l);
                left[j] = l;
                right[j] = r;
                order[j] = k;
            }
            work[i] = {_mm256_loadu_si256(reinterpret_cast<const __m256i*>(left)),
                       _mm256_loadu_si256(reinterpret_cast<const __m256i*>(right)),
                       _mm256_loadu_si256(reinterpret_cast<const __m256i*>(order)),
                       _mm256_setzero_si256()};
        }
        // rank[0] は常に 0。末尾の最大 7 要素はベクトル書き込み用の余白。
        std::vector<int> rank(std::size_t(size()) + 8);
        for (const Layer& a : layers_) {
            for (int i = 0; i <= (size() >> 6); ++i) {
                const Word& word = a.words[i];
                int base = word.prefix[0];
                for (int b = 0; b < 64 && i * 64 + b < size(); b += 8) {
                    const int* p = zeros.count[(word.bits >> b) & 255];
                    const auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
                    const auto val = _mm256_add_epi32(x, _mm256_set1_epi32(base));
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(rank.data() + i * 64 + b + 1), val);
                    if (b < 56) base += p[7];
                }
            }
            const auto z = _mm256_set1_epi32(a.zeros);
            for (Pack& w : work) {
                const auto l0 = _mm256_i32gather_epi32(rank.data(), w.l, 4);
                const auto r0 = _mm256_i32gather_epi32(rank.data(), w.r, 4);
                const auto count = _mm256_sub_epi32(r0, l0);
                const auto low = _mm256_cmpgt_epi32(count, w.k);
                const auto l1 = _mm256_add_epi32(z, _mm256_sub_epi32(w.l, l0));
                const auto r1 = _mm256_add_epi32(z, _mm256_sub_epi32(w.r, r0));
                w.l = _mm256_blendv_epi8(l1, l0, low);
                w.r = _mm256_blendv_epi8(r1, r0, low);
                w.k = _mm256_sub_epi32(w.k, _mm256_andnot_si256(low, count));
                // 上側を選んだレーンだけ、反転したマスク (-1) を引く。
                w.result = _mm256_sub_epi32(_mm256_add_epi32(w.result, w.result),
                                             _mm256_xor_si256(low, _mm256_set1_epi32(-1)));
            }
        }
        std::vector<T> out;
        out.reserve(queries.size());
        for (const Pack& w : work) {
            unsigned keys[8];
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(keys), w.result);
            for (unsigned key : keys) {
                if (out.size() < queries.size()) out.push_back(value(key));
            }
        }
        return out;
    }
#endif

    // 複数問を同じ段で進め、独立した rank の読み出しを並行させる。
    enum class Op { Kth, Less, Equal };
    template <class> friend class RangeDistinct;
    template <Op op, class R, class Request>
    std::vector<R> batch(const std::vector<Request>& queries) const {
        constexpr int block = 1024;
        Query work[block];
        int ids[block];
        std::vector<R> out;
        out.reserve(queries.size());
        for (std::size_t start = 0; start < queries.size(); start += block) {
            const int len = int(std::min<std::size_t>(queries.size() - start, block));
            int n = 0;
            for (int i = 0; i < len; ++i) {
                const auto& request = queries[start + i];
                const int l = std::get<0>(request), r = std::get<1>(request);
                const auto& x = [&]() -> const auto& {
                    if constexpr (std::tuple_size_v<Request> == 2) return std::get<0>(request);
                    else return std::get<2>(request);
                }();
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
                        if constexpr (Compressed && op == Op::Equal) {
                            int left = l, right = r;
                            if (locate_leaf(left, right, q)) {
                                out.back() = right - left;
                                continue;
                            }
                        }
                        ids[n] = i;
                        work[n++] = {l, r, 0, q};
                    }
                }
            }
            if (!n) continue;
            int h = levels();
            for (const Layer& a : layers_) {
                --h;
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 4
#endif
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
        std::vector<U> cur(n);
        original_.resize(n);
        std::iota(original_.begin(), original_.end(), 0);
        int height = 0;
        if constexpr (Compressed) {
            keys_.clear();
            for (int i : wavelet_detail::sorted_indices(a)) {
                if (keys_.empty() || keys_.back() < a[i]) keys_.push_back(a[i]);
                cur[i] = U(keys_.size() - 1);
            }
            bounds_.build(keys_);
            if (n) height = wavelet_detail::width(keys_.size() - 1);
            leaves_.clear();
            if (height >= 7) leaves_.resize(keys_.size());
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
            for (int i = 0; i < n; ++i) cur[i] = U(U(a[i]) - base_);
        }
        layers_.resize(height);
        if (!height) return;
        std::vector<U> ones(n);
        std::vector<int> indices(n);
        for (int d = 0; d < height; ++d) {
            const int h = height - 1 - d;
            Layer& layer = layers_[d];
            layer.words.resize((n >> 6) + 1);
            int p = 0, q = 0;
            for (int j = 0; j <= (n >> 6); ++j) {
                const int start = j * 64, len = std::min(64, n - start);
                const int before = q;
                std::uint64_t bits = 0;
                int b = 0;
#if defined(__AVX2__)
                if constexpr (sizeof(U) == 4) {
                    const auto shift = _mm_cvtsi32_si128(31 - h);
                    for (; b + 8 <= len; b += 8) {
                        const int i = start + b;
                        const auto keys = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(cur.data() + i));
                        const auto ids = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(original_.data() + i));
                        const int mask = _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_sll_epi32(keys, shift)));
                        bits |= std::uint64_t(mask) << b;
                        const auto left = wavelet_detail::permutation(mask ^ 255);
                        const auto right = wavelet_detail::permutation(mask);
                        // p, q <= i。両側に 8 個書いても未読領域に届かず、余分な分は次回上書きする。
                        const auto put = [] (void* dst, __m256i v, __m256i perm) {
                            _mm256_storeu_si256(static_cast<__m256i*>(dst), _mm256_permutevar8x32_epi32(v, perm));
                        };
                        put(cur.data() + p, keys, left);
                        put(original_.data() + p, ids, left);
                        put(ones.data() + q, keys, right);
                        put(indices.data() + q, ids, right);
                        const int cnt = __builtin_popcount(unsigned(mask));
                        p += 8 - cnt;
                        q += cnt;
                    }
                }
#endif
                for (; b < len; ++b) {
                    const U v = cur[start + b];
                    const int high = (v >> h) & 1;
                    bits |= std::uint64_t(high) << b;
                    // 0 は読み終えた領域へ書き戻す。分岐を避け、採用しない側は次に上書きする。
                    cur[p] = ones[q] = v;
                    original_[p] = indices[q] = original_[start + b];
                    p += 1 - high;
                    q += high;
                }
                layer.words[j] = {bits, {start - before, before}};
            }
            layer.zeros = p;
            for (Word& w : layer.words) w.prefix[1] += p;
            if (h || !leaves_.empty()) std::copy_n(ones.begin(), q, cur.begin() + p);
            std::copy_n(indices.begin(), q, original_.begin() + p);
        }
        if constexpr (Compressed) {
            if (!leaves_.empty()) {
                int first = 0;
                for (int i = 1; i < n; ++i) {
                    if (cur[i] == cur[first]) continue;
                    leaves_[cur[first]] = {first, i};
                    first = i;
                }
                leaves_[cur[first]] = {first, n};
            }
        }
    }

    int size() const { return int(original_.size()); }
    bool empty() const { return original_.empty(); }
    int levels() const { return int(layers_.size()); }
    std::size_t memory_usage() const {
        std::size_t bytes = layers_.capacity() * sizeof(Layer) + original_.capacity() * sizeof(int)
                            + keys_.capacity() * sizeof(T) + bounds_.memory_usage()
                            + leaves_.capacity() * sizeof(std::pair<int, int>);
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
        return bounds_.template find<false>(keys_, x);
    }
    int upper_id(const T& x) const {
        static_assert(Compressed);
        return bounds_.template find<true>(keys_, x);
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
#if defined(__AVX2__)
        if constexpr (sizeof(U) <= 4) {
            // rank 表が大きすぎる場合や少数のクエリでは、元のビット列を直接参照する。
            if (levels() >= 6 && size() <= (1 << 19) && v.size() >= 2048 &&
                v.size() >= original_.size() / 2) return wide_kth(v);
        }
#endif
        return batch<Op::Kth, T>(v);
    }
    std::vector<int> count_lt_batch(const std::vector<std::tuple<int, int, T>>& v) const {
        return batch<Op::Less, int>(v);
    }
    std::vector<int> count_batch(const std::vector<std::tuple<int, int, T>>& v) const {
        return batch<Op::Equal, int>(v);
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
        std::vector<int> prev(a.size());
        int last = -1;
        // 安定ソートしてあるので同じ値の直前の要素がそのまま前回の出現位置になる。
        for (int i : wavelet_detail::sorted_indices(a)) {
            prev[i] = last < 0 || a[last] < a[i] ? -1 : last;
            last = i;
        }
        previous_.build(prev);
    }

    int size() const { return previous_.size(); }
    bool empty() const { return previous_.empty(); }
    int count(int l, int r) const { return previous_.count_lt(l, r, l); }
    std::vector<int> count_batch(const std::vector<std::pair<int, int>>& ranges) const {
        return previous_.batch<WaveletMatrix<int>::Op::Less, int>(ranges);
    }
};

#endif // WaveletMatrix_HPP
