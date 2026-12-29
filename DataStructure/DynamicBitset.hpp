#ifndef DynamicBitset_HPP
#define DynamicBitset_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace subset_sum_detail { struct BitDP; }

// 添字 0 が最下位。最後の語の未使用部分は常に 0 に保つ。
class DynamicBitset {
    friend struct subset_sum_detail::BitDP;
    using Word = std::uint64_t;
    static constexpr Word full = ~Word(0);
    int n_ = 0;
    std::vector<Word> words;

    static int word_count(int n) {
        if (n < 0) throw std::length_error("DynamicBitset: negative size");
        return n / 64 + (n % 64 != 0);
    }
    static Word mask(int i) { return Word(1) << (i & 63); }
    static Word through(int i) { return full >> (63 - (i & 63)); }
    static int highest(Word w) { return 63 - __builtin_clzll(w); }
    void trim() {
        if (n_ & 63) words.back() &= through(n_ - 1);
    }
    void check_size(const DynamicBitset& rhs) const {
        if (n_ != rhs.n_) throw std::invalid_argument("DynamicBitset: different sizes");
    }

    enum class Op { Set, Reset, Flip };
    template<Op op>
    static void apply(Word& w, Word bits) {
        if constexpr (op == Op::Set) w |= bits;
        if constexpr (op == Op::Reset) w &= ~bits;
        if constexpr (op == Op::Flip) w ^= bits;
    }
    template<Op op>
    DynamicBitset& update(int l, int r) {
        assert(0 <= l && l <= r && r <= n_);
        if (l == r) return *this;
        const int first = l >> 6, last = (r - 1) >> 6;
        const Word low = full << (l & 63), high = through(r - 1);
        if (first == last) {
            apply<op>(words[first], low & high);
        } else {
            apply<op>(words[first], low);
            for (int i = first + 1; i < last; ++i) apply<op>(words[i], full);
            apply<op>(words[last], high);
        }
        return *this;
    }

    // 上書き前の語だけを参照する向きに走査する。64 の倍数は語単位で処理。
    template<bool Left, bool Merge>
    DynamicBitset& shift(std::size_t k) {
        if (k == 0) return *this;
        if (k >= std::size_t(n_)) {
            if constexpr (!Merge) reset();
            return *this;
        }
        const int m = int(words.size()), d = int(k >> 6), s = int(k & 63);
        auto put = [&](int i, Word value) {
            if constexpr (Merge) words[i] |= value;
            else words[i] = value;
        };
        if constexpr (Left) {
            if (s == 0) {
                for (int i = m - 1; i >= d; --i) put(i, words[i - d]);
            } else {
                for (int i = m - 1; i > d; --i)
                    put(i, (words[i - d] << s) | (words[i - d - 1] >> (64 - s)));
                put(d, words[0] << s);
            }
            if constexpr (!Merge) std::fill_n(words.begin(), d, Word(0));
            trim();
        } else {
            if (s == 0) {
                for (int i = 0; i < m - d; ++i) put(i, words[i + d]);
            } else {
                for (int i = 0; i < m - d - 1; ++i)
                    put(i, (words[i + d] >> s) | (words[i + d + 1] << (64 - s)));
                put(m - d - 1, words.back() >> s);
            }
            if constexpr (!Merge) std::fill_n(words.end() - d, d, Word(0));
        }
        return *this;
    }

public:
    class Reference {
        friend class DynamicBitset;
        Word& w;
        Word bit_mask;
        Reference(Word& w, Word bits) : w(w), bit_mask(bits) {}

    public:
        operator bool() const { return (w & bit_mask) != 0; }
        Reference& operator=(bool value) {
            if (value) w |= bit_mask;
            else w &= ~bit_mask;
            return *this;
        }
        Reference& operator=(const Reference& other) { return *this = bool(other); }
        void flip() { w ^= bit_mask; }
    };

    DynamicBitset() = default;
    explicit DynamicBitset(int n, bool fill = false)
        : n_(n), words(word_count(n), fill ? full : 0) { trim(); }
    DynamicBitset(const DynamicBitset&) = default;
    DynamicBitset(DynamicBitset&& other) noexcept { swap(other); }
    DynamicBitset& operator=(DynamicBitset other) noexcept {
        swap(other);
        return *this;
    }
    void swap(DynamicBitset& other) noexcept {
        std::swap(n_, other.n_);
        words.swap(other.words);
    }
    int size() const { return n_; }
    bool empty() const { return n_ == 0; }
    void resize(int n, bool fill = false) {
        const int old = n_;
        words.resize(word_count(n), fill ? full : 0);
        n_ = n;
        if (n > old && fill && (old & 63)) words[old >> 6] |= full << (old & 63);
        trim();
    }

    bool test(int i) const {
        assert(0 <= i && i < n_);
        return (words[i >> 6] & mask(i)) != 0;
    }
    bool operator[](int i) const { return test(i); }
    Reference operator[](int i) {
        assert(0 <= i && i < n_);
        return Reference(words[i >> 6], mask(i));
    }
    DynamicBitset& set(int i) { (*this)[i] = true; return *this; }
    // ビット列の参照を区間の右端と取り違えない。
    template<class B, std::enable_if_t<std::is_same_v<B, bool> || std::is_same_v<B, Reference>
        || std::is_same_v<B, std::vector<bool>::reference>, int> = 0>
    DynamicBitset& set(int i, const B& value) { (*this)[i] = bool(value); return *this; }
    DynamicBitset& reset(int i) { (*this)[i] = false; return *this; }
    DynamicBitset& flip(int i) { (*this)[i].flip(); return *this; }
    DynamicBitset& set(int l, int r) { return update<Op::Set>(l, r); }
    DynamicBitset& reset(int l, int r) { return update<Op::Reset>(l, r); }
    DynamicBitset& flip(int l, int r) { return update<Op::Flip>(l, r); }
    DynamicBitset& set() { return set(0, n_); }
    DynamicBitset& reset() { return reset(0, n_); }
    DynamicBitset& flip() { return flip(0, n_); }

    bool any() const {
        for (Word w : words) if (w) return true;
        return false;
    }
    bool none() const { return !any(); }
    bool all_set() const { return count() == n_; }
    int count() const {
        int res = 0;
        for (Word w : words) res += __builtin_popcountll(w);
        return res;
    }
    int count(int l, int r) const {
        assert(0 <= l && l <= r && r <= n_);
        if (l == r) return 0;
        const int first = l >> 6, last = (r - 1) >> 6;
        const Word low = full << (l & 63), high = through(r - 1);
        if (first == last) return __builtin_popcountll(words[first] & low & high);
        int res = __builtin_popcountll(words[first] & low) + __builtin_popcountll(words[last] & high);
        for (int i = first + 1; i < last; ++i) res += __builtin_popcountll(words[i]);
        return res;
    }
    int count_and(const DynamicBitset& rhs) const {
        check_size(rhs);
        int res = 0;
        for (int i = 0; i < int(words.size()); ++i)
            res += __builtin_popcountll(words[i] & rhs.words[i]);
        return res;
    }
    bool intersects(const DynamicBitset& rhs) const {
        check_size(rhs);
        for (int i = 0; i < int(words.size()); ++i)
            if (words[i] & rhs.words[i]) return true;
        return false;
    }

    // i は含めず、見つからない場合はいずれも -1。
    int find_next(int i) const {
        if (n_ == 0 || i >= n_ - 1) return -1;
        i = std::max(i, -1) + 1;
        int j = i >> 6;
        Word w = words[j] & (full << (i & 63));
        while (!w) {
            if (++j == int(words.size())) return -1;
            w = words[j];
        }
        return (j << 6) + __builtin_ctzll(w);
    }
    int find_prev(int i) const {
        if (i <= 0 || n_ == 0) return -1;
        i = std::min(i, n_) - 1;
        int j = i >> 6;
        Word w = words[j] & through(i);
        while (!w) {
            if (--j < 0) return -1;
            w = words[j];
        }
        return (j << 6) + highest(w);
    }
    int find_first() const { return find_next(-1); }
    int find_last() const { return find_prev(n_); }
    template<class F>
    void for_each_set_bit(F&& visit) const {
        for (int i = 0; i < int(words.size()); ++i)
            for (Word w = words[i]; w; w &= w - 1)
                visit((i << 6) + __builtin_ctzll(w));
    }

    DynamicBitset& operator&=(const DynamicBitset& rhs) {
        check_size(rhs);
        for (int i = 0; i < int(words.size()); ++i) words[i] &= rhs.words[i];
        return *this;
    }
    DynamicBitset& operator|=(const DynamicBitset& rhs) {
        check_size(rhs);
        for (int i = 0; i < int(words.size()); ++i) words[i] |= rhs.words[i];
        return *this;
    }
    DynamicBitset& operator^=(const DynamicBitset& rhs) {
        check_size(rhs);
        for (int i = 0; i < int(words.size()); ++i) words[i] ^= rhs.words[i];
        return *this;
    }
    DynamicBitset operator~() const {
        DynamicBitset z(*this);
        z.flip();
        return z;
    }
    friend DynamicBitset operator&(DynamicBitset x, const DynamicBitset& y) { x &= y; return x; }
    friend DynamicBitset operator|(DynamicBitset x, const DynamicBitset& y) { x |= y; return x; }
    friend DynamicBitset operator^(DynamicBitset x, const DynamicBitset& y) { x ^= y; return x; }
    friend bool operator==(const DynamicBitset& x, const DynamicBitset& y) {
        return x.n_ == y.n_ && x.words == y.words;
    }
    friend bool operator!=(const DynamicBitset& x, const DynamicBitset& y) { return !(x == y); }
    DynamicBitset& operator<<=(std::size_t k) { return shift<true, false>(k); }
    DynamicBitset& operator>>=(std::size_t k) { return shift<false, false>(k); }
    friend DynamicBitset operator<<(DynamicBitset x, std::size_t k) { x <<= k; return x; }
    friend DynamicBitset operator>>(DynamicBitset x, std::size_t k) { x >>= k; return x; }
    // 追加領域 O(1) で *this |= (*this << k) または *this |= (*this >> k)。
    DynamicBitset& shift_or(std::size_t k) { return shift<true, true>(k); }
    DynamicBitset& shift_or_right(std::size_t k) { return shift<false, true>(k); }
};

#endif // DynamicBitset_HPP
