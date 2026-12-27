#ifndef MKREEM_OCCURRENCE_INDEX_HPP
#define MKREEM_OCCURRENCE_INDEX_HPP

#include "Compression.hpp"
#include <cstdint>

// 静的な列の出現位置を値ごとにまとめて保持する。添字・出現順は 0 始まり。
template<class T>
class OccurrenceIndex {
    struct Block {
        std::uint64_t bits = 0;
        int prefix = 0;
    };

public:
    // 元の索引の破棄・再構築で無効になる非所有ビュー。
    class Positions {
        friend class OccurrenceIndex;
        inline static constexpr int dummy = 0;
        const int* p;
        int m, n;
        const Block* blocks;
        const int* partitions = nullptr;
        int shift = 0;

        Positions(const int* p, int m, int n, const Block* b)
            : p(p), m(m), n(n), blocks(b) {}

        int lower(int i) const {
            const int* it = p;
            int len = m;
            if (partitions) {
                int j = i >> shift;
                it += partitions[j];
                len = partitions[j + 1] - partitions[j];
                if (!len) return int(it - p);
            }
            while (len > 1) {
                int h = len / 2;
                it += (it[h - 1] < i) * h;
                len -= h;
            }
            return int(it - p) + (*it < i);
        }

    public:
        int size() const { return m; }
        bool empty() const { return m == 0; }
        const int* begin() const { return p; }
        const int* end() const { return p + m; }
        int operator[](int k) const {
            assert(0 <= k && k < m);
            return p[k];
        }
        int kth(int k) const { return 0 <= k && k < m ? p[k] : -1; }

        // [0, r) の個数。列の外にある端点は丸める。
        int rank(int r) const {
            if (!m || r <= 0) return 0;
            if (r >= n) return m;
            if (m == n) return r;
            if (blocks) {
                const Block& b = blocks[r >> 6];
                return b.prefix + __builtin_popcountll(b.bits & ((std::uint64_t(1) << (r & 63)) - 1));
            }
            return lower(r);
        }

        int next(int i) const { return kth(rank(i)); }
        int prev(int i) const { return kth((i >= n ? m : rank(i + 1)) - 1); }

        int count(int l, int r) const {
            assert(0 <= l && l <= r && r <= n);
            if (!m || l == r) return 0;
            if (m == 1) return unsigned(*p - l) < unsigned(r - l);
            if (m == n) return r - l;
            if (blocks || partitions) return rank(r) - rank(l);

            // 二つの lower_bound の比較を同時に進める。
            const int *a = p, *b = p;
            for (int len = m; len > 1; ) {
                int h = len / 2;
                a += (a[h - 1] < l) * h;
                b += (b[h - 1] < r) * h;
                len -= h;
            }
            return int(b - a) + (*b < r) - (*a < l);
        }

        int kth(int l, int r, int k) const {
            assert(0 <= l && l <= r && r <= n);
            if (k < 0 || k >= m) return -1;
            int start = rank(l);
            return k < m - start && p[start + k] < r ? p[start + k] : -1;
        }
    };

    OccurrenceIndex() = default;
    template<class Sequence>
    explicit OccurrenceIndex(const Sequence& a) { init(a); }

    template<class Sequence>
    void build(const Sequence& a) { *this = OccurrenceIndex(a); }

    int size() const { return int(pos.size()); }
    bool empty() const { return pos.empty(); }

    Positions positions(const T& x) const & {
        const int id = lookup(x);
        if (id < 0) return {&Positions::dummy, 0, size(), nullptr};
        const int first = offset[id], m = offset[std::size_t(id) + 1] - first;
        Positions result(pos.data() + first, m, size(), nullptr);
        if (m >= 64 && m < size()) {
            auto g = guide[first / 64];
            if (!g.shift) result.blocks = blocks.data() + g.start;
            else {
                result.partitions = partitions.data() + g.start;
                result.shift = g.shift;
            }
        }
        return result;
    }
    Positions positions(const T&) const && = delete;

    int count(const T& x) const { return positions(x).size(); }
    int count(int l, int r, const T& x) const { return positions(x).count(l, r); }
    int rank(int r, const T& x) const { return positions(x).rank(r); }
    bool contains(const T& x) const { return count(x) != 0; }
    bool contains(int l, int r, const T& x) const { return kth(l, r, x, 0) >= 0; }

    // 探索の起点 i を含む。見つからなければ -1。
    int next(int i, const T& x) const { return positions(x).next(i); }
    int prev(int i, const T& x) const { return positions(x).prev(i); }
    int kth(const T& x, int k) const { return positions(x).kth(k); }
    int kth(int l, int r, const T& x, int k) const { return positions(x).kth(l, r, k); }

private:
    static constexpr bool integral = std::is_integral_v<T> && sizeof(T) <= 8;
    struct Slot {
        std::conditional_t<integral, T, int> key{};
        int id = -1;
    };
    std::vector<int> pos, offset;
    std::uint64_t base = 0;
    std::vector<Slot> table;
    std::vector<T> keys;
    struct Guide { int start, shift; };
    std::vector<Guide> guide;
    std::vector<Block> blocks;
    std::vector<int> partitions;

    // 狭い整数値域は直接参照。疎な場合だけ長さに上限のある線形探索を使う。
    static constexpr int probe_limit = 64;
    std::size_t slot(const T& x) const {
        std::uint64_t z = std::uint64_t(x);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        std::size_t i = ((z >> 32) * table.size()) >> 32;
        for (int j = 0; j < probe_limit; ++j) {
            if (table[i].id < 0 || table[i].key == x) return i;
            if (++i == table.size()) i = 0;
        }
        return table.size();
    }

    int lookup(const T& x) const {
        if (empty()) return -1;
        if constexpr (integral) {
            if (!table.empty()) {
                std::size_t i = slot(x);
                return i == table.size() ? -1 : table[i].id;
            }
            if (keys.empty()) {
                std::uint64_t i = std::uint64_t(x) - base;
                return i < offset.size() - 1 ? int(i) : -1;
            }
        }
        auto it = std::lower_bound(keys.begin(), keys.end(), x);
        return it == keys.end() || x < *it ? -1 : int(it - keys.begin());
    }

    // 先に各列の終端を求め、後ろから詰めると、終端の配列がそのまま開始位置になる。
    template<class Id>
    void scatter(int n, std::size_t kinds, Id id) {
        offset.assign(kinds + 1, 0);
        for (int i = 0; i < n; ++i) ++offset[id(i)];
        std::partial_sum(offset.begin(), offset.end(), offset.begin());
        pos.resize(n);
        for (int i = n; i-- > 0; ) pos[--offset[id(i)]] = i;
    }

    template<class Sequence>
    bool hash_group(const Sequence& a, int n, std::size_t capacity) {
        table.resize(capacity);
        std::vector<int> ids(n);
        int kinds = 0;
        for (int i = 0; i < n; ++i) {
            auto j = slot(a[i]);
            if (j == table.size()) return false;
            auto& s = table[j];
            if (s.id < 0) {
                if (std::size_t(kinds) == capacity / 2) return false;
                s = {a[i], kinds++};
            }
            ids[i] = s.id;
        }
        scatter(n, kinds, [&](int i) { return ids[i]; });
        return true;
    }

    template<class Sequence>
    void group(const Sequence& a, int n) {
        if constexpr (integral) {
            T lo = a[0], hi = lo;
            for (int i = 1; i < n; ++i) {
                T x = a[i];
                if (x < lo) lo = x;
                if (hi < x) hi = x;
            }
            base = std::uint64_t(lo);
            const auto span = std::uint64_t(hi) - base;
            if (span == 0) {
                offset = {0, n};
                pos.resize(n);
                std::iota(pos.begin(), pos.end(), 0);
                return;
            }
            if (span < 2ULL * n && span < std::uint64_t(std::numeric_limits<int>::max())) {
                scatter(n, span + 1, [&](int i) { return std::uint64_t(a[i]) - base; });
                return;
            }

            // 値域が広くても少数の値の繰り返しなら、小さい表で十分。
            if (n > 2048) {
                if (hash_group(a, n, 4096)) return;
                table.clear();
            }
            if (hash_group(a, n, 2ULL * n)) return;
            // 衝突が集中した場合も二次時間にならないよう座標圧縮に切り替える。
            std::vector<Slot>().swap(table);
        }
        if constexpr (std::is_same_v<Sequence, std::vector<T>>) {
            auto ids = compression_detail::ranks(a, &keys);
            scatter(n, keys.size(), [&](int i) { return ids[i]; });
        } else {
            auto ids = compression_detail::ranks(std::vector<T>(a.begin(), a.end()), &keys);
            scatter(n, keys.size(), [&](int i) { return ids[i]; });
        }
    }

    template<class Sequence>
    void init(const Sequence& a) {
        static_assert(std::is_same_v<T, typename Sequence::value_type>,
                      "OccurrenceIndex<T> requires a sequence of T");
        const int n = compression_detail::size_of(a.size());
        if (!n) return;
        if constexpr (integral && sizeof(T) == 1) {
            // 文字列などでは値域の走査・ハッシュ・座標圧縮をすべて省く。
            base = std::uint64_t(std::numeric_limits<T>::lowest());
            const auto span = std::uint64_t(std::numeric_limits<T>::max()) - base;
            scatter(n, span + 1, [&](int i) { return std::uint64_t(a[i]) - base; });
        } else {
            group(a, n);
        }
        // 頻出値だけ 64 位置ごとの累積個数とビット列を併設する。対象は高々 64 種。
        const int words = (n - 1) / 64 + 1;
        if (n <= 64 || offset.size() == 2) return;
        std::size_t heavy = 0, medium = 0;
        for (std::size_t i = 1; i < offset.size(); ++i) {
            int m = offset[i] - offset[i - 1];
            if (m < 64 || m == n) continue;
            if (m >= words) ++heavy;
            else medium += m;
        }
        if (!heavy && !medium) return;
        guide.resize(n / 64);
        blocks.resize(heavy * words);
        partitions.reserve(medium);
        int start = 0;
        for (std::size_t i = 1; i < offset.size(); ++i) {
            int l = offset[i - 1], r = offset[i];
            if (r - l < 64) continue;
            // 長さ 64 以上の列どうしは開始ブロックが異なる。
            if (r - l < words) {
                // 中頻度では位置をほぼ出現数と同数の区画に分けて探索範囲を絞る。
                int shift = 6;
                while (((n - 1) >> shift) >= r - l - 1) ++shift;
                guide[l / 64] = {int(partitions.size()), shift};
                int len = ((n - 1) >> shift) + 2;
                partitions.resize(partitions.size() + len);
                int* p = partitions.data() + guide[l / 64].start;
                for (int j = l; j < r; ++j) ++p[(pos[j] >> shift) + 1];
                std::partial_sum(p, p + len, p);
                continue;
            }
            guide[l / 64] = {start, 0};
            Block* b = blocks.data() + start;
            for (int j = l; j < r; ++j) b[pos[j] >> 6].bits |= std::uint64_t(1) << (pos[j] & 63);
            int sum = 0;
            for (int j = 0; j < words; ++j) {
                b[j].prefix = sum;
                sum += __builtin_popcountll(b[j].bits);
            }
            start += words;
        }
    }
};

template<class Sequence>
OccurrenceIndex(const Sequence&) -> OccurrenceIndex<typename Sequence::value_type>;

#endif // MKREEM_OCCURRENCE_INDEX_HPP
