#ifndef FastSet_HPP
#define FastSet_HPP

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

// [0, n) の整数集合。第 0 層は各値の有無、上の層は直下の各 64 ビット語が非空かを表す。
// contains は O(1)、更新と前後検索は最悪 O(1 + log_64 n)。
class FastSet {
    using Word = std::uint64_t;
    static constexpr int max_levels = (std::numeric_limits<int>::digits + 5) / 6;

    int n = 0, count = 0, levels = 0;
    int offset[max_levels + 1] = {};
    std::vector<Word> words;

    static Word bit_at(int x) { return Word(1) << (x % 64); }

    void swap(FastSet& other) noexcept {
        std::swap(n, other.n);
        std::swap(count, other.count);
        std::swap(levels, other.levels);
        std::swap(offset, other.offset);
        words.swap(other.words);
    }

    bool update(int x, bool add) {
        if (x < 0 || x >= n || contains(x) == add) return false;
        count += add ? 1 : -1;
        for (int h = 0; h < levels; ++h) {
            Word& w = words[offset[h] + x / 64];
            const Word mask = bit_at(x);
            w ^= mask;
            // 空と非空が切り替わったときだけ、上の層の対応ビットも反転する。
            if (add ? w != mask : w != 0) break;
            x /= 64;
        }
        return true;
    }

    template<bool Forward>
    static int extreme(Word w) {
        // 非空の語で最下位または最上位の 1 を探す。
        if constexpr (Forward) return __builtin_ctzll(w);
        else return std::numeric_limits<unsigned long long>::digits - 1 - __builtin_clzll(w);
    }

    template<bool Forward>
    std::optional<int> search(int x) const {
        for (int h = 0; ; ++h) {
            const int group = x / 64;
            Word w = words[offset[h] + group];
            if constexpr (Forward) w &= ~Word(0) << (x % 64);
            else w &= ~Word(0) >> (63 - x % 64);
            if (w) {
                // 上の層のビット番号は、そのまま直下の非空な語の番号になる。
                int i = group * 64 + extreme<Forward>(w);
                while (h > 0) {
                    w = words[offset[--h] + i];
                    i = i * 64 + extreme<Forward>(w);
                }
                return i;
            }
            // この語は探索済み。隣の語から先を上の層で探す。
            x = group + (Forward ? 1 : -1);
            if (x < 0 || x >= offset[h + 1] - offset[h]) return std::nullopt;
        }
    }

public:
    FastSet() = default;
    explicit FastSet(int universe_size) : n(universe_size) {
        if (n < 0) throw std::length_error("FastSet: negative universe size");
        for (int len = n; len > 0; ) {
            len = 1 + (len - 1) / 64;
            offset[levels + 1] = offset[levels] + len;
            ++levels;
            if (len == 1) break;
        }
        words.resize(offset[levels]);
    }

    // ムーブ元は値域も空にし、語の配列と各層の情報を常に一致させる。
    FastSet(const FastSet&) = default;
    FastSet(FastSet&& other) noexcept { swap(other); }
    FastSet& operator=(FastSet other) noexcept {
        swap(other);
        return *this;
    }

    // present(i) を 0 から順に各 1 回呼び出し、全層を下から構築する。
    template<class F>
    FastSet(int universe_size, F present) : FastSet(universe_size) {
        for (int i = 0; i < n; ) {
            const int len = std::min(64, n - i);
            Word w = 0;
            for (int j = 0; j < len; ++j) {
                const bool on = static_cast<bool>(present(i + j));
                w |= Word(on) << j;
                count += on;
            }
            words[i / 64] = w;
            i += len;
        }
        for (int h = 1; h < levels; ++h) {
            for (int i = 0; i < offset[h] - offset[h - 1]; ++i) {
                if (words[offset[h - 1] + i]) words[offset[h] + i / 64] |= bit_at(i);
            }
        }
    }

    int universe_size() const { return n; }
    int size() const { return count; }
    bool empty() const { return count == 0; }
    void clear() {
        std::fill(words.begin(), words.end(), Word(0));
        count = 0;
    }
    bool contains(int x) const { return 0 <= x && x < n && (words[x / 64] & bit_at(x)); }

    // 集合が変化したときだけ true。値域外の更新は何もしない。
    bool insert(int x) { return update(x, true); }
    bool erase(int x) { return update(x, false); }

    std::optional<int> next_ge(int x) const {
        if (empty() || x >= n) return std::nullopt;
        return search<true>(std::max(x, 0));
    }
    std::optional<int> prev_le(int x) const {
        if (empty() || x < 0) return std::nullopt;
        return search<false>(std::min(x, n - 1));
    }
};

#endif // FastSet_HPP
