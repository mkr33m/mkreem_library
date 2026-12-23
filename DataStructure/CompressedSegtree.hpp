#ifndef CompressedSegtree_HPP
#define CompressedSegtree_HPP

#include <cassert>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../Algorithm/Compression.hpp"
#include "Segtree.hpp"

// 更新する座標だけを登録する。ID は座標の昇順。op は非可換でもよい。
template <class S, auto op, auto e, class Coord = long long>
class CompressedSegtree {
    using Tree = Segtree<S, op, e>;
    using U = unsigned long long;
    static constexpr bool integer = std::is_integral_v<Coord> && sizeof(Coord) <= sizeof(U);
    std::vector<Coord> points_;
    Tree tree_;
    std::vector<int> start_;
    int shift_ = 0, trim_ = 0;
    struct LocalIndex {
        std::size_t offset;
        int shift;
    };
    std::vector<LocalIndex> local_;
    std::vector<int> local_start_;

    static void check_size(std::size_t n) {
        if (n > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::length_error("CompressedSegtree: too many points");
    }

    // 整数は基準点からの距離の上位ビットで探索範囲を絞る。
    // 符号付きの両極を含む場合にも、差は unsigned で正確に表せる。
    int append_index(int l, int r, std::vector<int>& table) const {
        const U base = U(points_[l]), span = U(points_[r - 1]) - base;
        int shift = 0;
        // 1 点なら span = 0。2 点以上なら最上位ビットだけで必ず打ち切れる。
        while ((span >> shift) >= U(r - l)) ++shift;
        if (!shift) return 0; // 連続する座標なら距離だけで ID が決まる
        const std::size_t offset = table.size();
        table.resize(offset + (span >> shift) + 2);
        std::size_t next = offset;
        for (int i = l; i < r; ++i) {
            const U b = (U(points_[i]) - base) >> shift;
            while (next <= offset + b) table[next++] = i;
        }
        table[next] = r;
        return shift;
    }

    void build_index() {
        if constexpr (integer) {
            if (empty()) return;
            // 両端の少数の外れ値だけで区画が粗くなる場合は、それらを別に探す。
            const int tail = size() / 128;
            if ((U(points_.back()) - U(points_.front())) / 2 >
                U(points_[size() - 1 - tail]) - U(points_[tail])) trim_ = tail;
            shift_ = append_index(trim_, size() - trim_, start_);
            // 64 点以上の区画にだけ、局所的な値域で同じ表を作る。
            // 該当する区画の先頭 ID は互いに 64 以上離れるので上位ビットだけで一意。
            for (std::size_t b = 1; b < start_.size(); ++b) {
                const int l = start_[b - 1], r = start_[b];
                if (r - l < 64) continue;
                if (local_.empty()) local_.resize(size() >> 6);
                const std::size_t offset = local_start_.size();
                local_[l >> 6] = {offset, append_index(l, r, local_start_)};
            }
        }
    }

    template <bool Upper, bool Registered = false>
    int bound(const Coord& x) const {
        auto before = [&](int k) { return Upper ? !(x < points_[k]) : points_[k] < x; };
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
            if (empty()) return 0;
            const int end = size() - trim_;
            if (x < points_[trim_]) return search(0, trim_);
            if (points_[end - 1] < x) return search(end, trim_);
            const U offset = U(x) - U(points_[trim_]);
            if (!shift_) return trim_ + static_cast<int>(offset) + Upper;
            const U b = offset >> shift_;
            int i = start_[b], len = start_[b + 1] - i;
            if (len >= 64) {
                const auto& local = local_[i >> 6];
                if (x < points_[i]) return i;
                if (points_[i + len - 1] < x) return i + len;
                const U distance = U(x) - U(points_[i]);
                if (!local.shift) return i + static_cast<int>(distance) + Upper;
                const auto p = local.offset + (distance >> local.shift);
                i = local_start_[p];
                len = local_start_[p + 1] - i;
            }
            // 次の区画の点は必ず x より大きい。末尾に余裕があれば 4 点を並列に比較。
            // 登録済みの x は区画内にあるため 4 点目との比較も省ける。
            if (len <= 4 && i + 4 <= size())
                return i + before(i) + before(i + 1) + before(i + 2) + (!Registered && before(i + 3));
            return search(i, len);
        } else {
            return search(0, size());
        }
    }

    int registered_id(const Coord& x) const {
        const int i = bound<false, true>(x);
        assert(i < size() && !(points_[i] < x) && !(x < points_[i]));
        return i;
    }

public:
    CompressedSegtree() = default;

    explicit CompressedSegtree(std::vector<Coord> coords) : points_(std::move(coords)) {
        compression_detail::normalize(points_);
        check_size(points_.size());
        if (points_.size() < points_.capacity() / 2) points_.shrink_to_fit();
        tree_ = Tree(static_cast<int>(points_.size()));
        build_index();
    }

    explicit CompressedSegtree(const std::vector<std::pair<Coord, S>>& initial) {
        check_size(initial.size());
        std::size_t count = initial.empty() ? 0 : 1;
        bool sorted = true;
        for (std::size_t j = 1; j < initial.size(); ++j) {
            if (initial[j - 1].first < initial[j].first) ++count;
            else if (initial[j].first < initial[j - 1].first) {
                sorted = false;
                break;
            }
        }
        std::vector<S> values;
        if (sorted) {
            // 整列済みなら座標と ID の一時配列を作らず、重複する値だけを合成する。
            points_.reserve(count);
            values.reserve(count);
            for (const auto& [x, v] : initial) {
                if (count == initial.size() || points_.empty() || points_.back() < x) {
                    points_.push_back(x);
                    values.push_back(v);
                } else values.back() = op(std::move(values.back()), v);
            }
        } else {
            std::vector<Coord> coords;
            coords.reserve(initial.size());
            for (const auto& p : initial) coords.push_back(p.first);
            auto [ids, points] = compress_with_values(coords);
            points_ = std::move(points);
            // 同一座標の値はソート順によらず入力順に合成する。
            values.assign(points_.size(), e());
            for (std::size_t j = 0; j < ids.size(); ++j) {
                const int i = ids[j];
                values[i] = op(std::move(values[i]), initial[j].second);
            }
        }
        tree_ = Tree(values);
        build_index();
    }

    int size() const { return tree_.size(); }
    bool empty() const { return tree_.empty(); }
    void clear() { tree_.clear(); }

    int lower_bound(const Coord& x) const { return bound<false>(x); }
    int upper_bound(const Coord& x) const { return bound<true>(x); }
    int id(const Coord& x) const {
        const int i = lower_bound(x);
        return i == size() || x < points_[i] ? -1 : i;
    }
    bool contains(const Coord& x) const { return id(x) >= 0; }
    Coord point(int i) const {
        assert(0 <= i && i < size());
        return points_[i];
    }

    S get_by_id(int i) const { return tree_.get(i); }
    void set_by_id(int i, S value) { tree_.set(i, std::move(value)); }
    void add_by_id(int i, S value) { tree_.add(i, std::move(value)); }
    S prod_by_id(int l, int r) const { return tree_.prod(l, r); }

    S get(const Coord& x) const {
        const int i = id(x);
        return i < 0 ? e() : get_by_id(i);
    }
    void set(const Coord& x, S value) { set_by_id(registered_id(x), std::move(value)); }
    void add(const Coord& x, S value) { add_by_id(registered_id(x), std::move(value)); }
    S prod(const Coord& l, const Coord& r) const {
        assert(!(r < l));
        return prod_by_id(lower_bound(l), lower_bound(r));
    }
    S all_prod() const { return tree_.all_prod(); }

    template <class F>
    int max_right_by_id(int l, F f) const { return tree_.max_right(l, std::move(f)); }
    template <auto f>
    int max_right_by_id(int l) const { return max_right_by_id(l, f); }
    template <class F>
    int min_left_by_id(int r, F f) const { return tree_.min_left(r, std::move(f)); }
    template <auto f>
    int min_left_by_id(int r) const { return min_left_by_id(r, f); }

    // 座標版は両方向とも、追加すると初めて f が偽になる点を返す。
    template <class F>
    std::optional<Coord> max_right(const Coord& l, F f) const {
        const int i = max_right_by_id(lower_bound(l), std::move(f));
        if (i == size()) return std::nullopt;
        return points_[i];
    }
    template <auto f>
    std::optional<Coord> max_right(const Coord& l) const { return max_right(l, f); }
    template <class F>
    std::optional<Coord> min_left(const Coord& r, F f) const {
        const int i = min_left_by_id(lower_bound(r), std::move(f));
        if (!i) return std::nullopt;
        return points_[i - 1];
    }
    template <auto f>
    std::optional<Coord> min_left(const Coord& r) const { return min_left(r, f); }
};

#endif // CompressedSegtree_HPP
