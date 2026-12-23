#ifndef SegtreeCoordinateIndex_HPP
#define SegtreeCoordinateIndex_HPP

#include <cassert>
#include <cstddef>
#include <type_traits>
#include <vector>

namespace segtree_detail {
// 狭義単調増加の座標列用。構築時と同じ列を渡す。参照を持たず、木をコピー・移動できる。
template <class Coord>
class CoordinateIndex {
    using U = unsigned long long;
    static constexpr bool integer = std::is_integral_v<Coord> && sizeof(Coord) <= sizeof(U);
    std::vector<int> start_;
    int shift_ = 0, trim_ = 0;
    struct LocalIndex {
        std::size_t offset;
        int shift;
    };
    std::vector<LocalIndex> local_;
    std::vector<int> local_start_;

    // 整数は基準点からの距離の上位ビットで探索範囲を絞る。
    // 符号付きの両極を含む場合にも、差は unsigned で正確に表せる。
    static int append_index(const std::vector<Coord>& points, int l, int r, std::vector<int>& table) {
        const U base = U(points[l]), span = U(points[r - 1]) - base;
        int shift = 0;
        // 1 点なら span = 0。2 点以上なら最上位ビットだけで必ず打ち切れる。
        while ((span >> shift) >= U(r - l)) ++shift;
        if (!shift) return 0; // 連続する座標なら距離だけで ID が決まる
        const std::size_t offset = table.size();
        table.resize(offset + (span >> shift) + 2);
        std::size_t next = offset;
        for (int i = l; i < r; ++i) {
            const U b = (U(points[i]) - base) >> shift;
            while (next <= offset + b) table[next++] = i;
        }
        table[next] = r;
        return shift;
    }

public:
    void build(const std::vector<Coord>& points) {
        if constexpr (integer) {
            const int n = static_cast<int>(points.size());
            if (!n) return;
            // 両端の少数の外れ値だけで区画が粗くなる場合は、それらを別に探す。
            const int tail = n / 128;
            if ((U(points.back()) - U(points.front())) / 2 >
                U(points[n - 1 - tail]) - U(points[tail])) trim_ = tail;
            shift_ = append_index(points, trim_, n - trim_, start_);
            // 64 点以上の区画にだけ、局所的な値域で同じ表を作る。
            // 該当する区画の先頭 ID は互いに 64 以上離れるので上位ビットだけで一意。
            for (std::size_t b = 1; b < start_.size(); ++b) {
                const int l = start_[b - 1], r = start_[b];
                if (r - l < 64) continue;
                if (local_.empty()) local_.resize(n >> 6);
                const std::size_t offset = local_start_.size();
                local_[l >> 6] = {offset, append_index(points, l, r, local_start_)};
            }
        }
    }

    template <bool Upper = false, bool Registered = false>
    int bound(const std::vector<Coord>& points, const Coord& x) const {
        const int n = static_cast<int>(points.size());
        auto before = [&](int k) { return Upper ? !(x < points[k]) : points[k] < x; };
        auto search = [&](int i, int len) {
            // どちらに進んでも残りの長さを ceil(len / 2) に揃える。
            while (len > 1) {
                const int half = len / 2;
                i += before(i + half - 1) ? half : 0;
                len -= half;
            }
            if constexpr (Registered) return i;
            return i + (len && before(i));
        };
        if constexpr (integer) {
            if (!n) return 0;
            const int end = n - trim_;
            if (x < points[trim_]) return search(0, trim_);
            if (points[end - 1] < x) return search(end, trim_);
            const U offset = U(x) - U(points[trim_]);
            if (!shift_) return trim_ + static_cast<int>(offset) + Upper;
            const U b = offset >> shift_;
            int i = start_[b], len = start_[b + 1] - i;
            if (len >= 64) {
                const auto& local = local_[i >> 6];
                if (x < points[i]) return i;
                if (points[i + len - 1] < x) return i + len;
                const U distance = U(x) - U(points[i]);
                if (!local.shift) return i + static_cast<int>(distance) + Upper;
                const auto p = local.offset + (distance >> local.shift);
                i = local_start_[p];
                len = local_start_[p + 1] - i;
            }
            // 次の区画の点は必ず x より大きい。末尾に余裕があれば 4 点を並列に比較。
            // 登録済みの x は区画内にあるため 4 点目との比較も省ける。
            if (len <= 4 && i <= n - 4)
                return i + before(i) + before(i + 1) + before(i + 2) + (!Registered && before(i + 3));
            return search(i, len);
        } else {
            return search(0, n);
        }
    }

    int registered_id(const std::vector<Coord>& points, const Coord& x) const {
        const int i = bound<false, true>(points, x);
        assert(i < static_cast<int>(points.size()) && !(points[i] < x) && !(x < points[i]));
        return i;
    }
};
} // namespace segtree_detail

#endif // SegtreeCoordinateIndex_HPP
