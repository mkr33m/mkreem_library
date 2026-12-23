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

    static void check_size(std::size_t n) {
        if (n > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::length_error("CompressedSegtree: too many points");
    }

    // 整数は基準点からの距離の上位ビットで探索範囲を絞る。
    // 符号付きの両極を含む場合にも、差は unsigned で正確に表せる。
    void build_index() {
        if constexpr (integer) {
            if (empty()) return;
            // 両端の少数の外れ値だけで区画が粗くなる場合は、それらを別に探す。
            const int tail = size() / 128;
            if ((U(points_.back()) - U(points_.front())) / 2 >
                U(points_[size() - 1 - tail]) - U(points_[tail])) trim_ = tail;
            const int end = size() - trim_;
            const U base = U(points_[trim_]), span = U(points_[end - 1]) - base;
            while ((span >> shift_) >= U(end - trim_)) ++shift_;
            if (!shift_) return; // 連続する座標なら距離だけで ID が決まる
            start_.resize((span >> shift_) + 2);
            std::size_t next = 0;
            for (int i = trim_; i < end; ++i) {
                const U b = (U(points_[i]) - base) >> shift_;
                while (next <= b) start_[next++] = i;
            }
            start_[next] = end;
        }
    }

    template <bool Upper>
    int bound(const Coord& x) const {
        if (empty()) return 0;
        int i = 0, len = size();
        if constexpr (integer) {
            if (x < points_[trim_]) len = trim_;
            else if (points_[size() - 1 - trim_] < x) {
                i = size() - trim_;
                len = trim_;
            } else {
                const U offset = U(x) - U(points_[trim_]);
                if (!shift_) return trim_ + static_cast<int>(offset) + Upper;
                const U b = offset >> shift_;
                i = start_[b];
                len = start_[b + 1] - i;
            }
            if (!len) return i;
        }
        auto before = [&](int k) { return Upper ? !(x < points_[k]) : points_[k] < x; };
        // どちらに進んでも残りの長さを ceil(len / 2) に揃える。
        while (len > 1) {
            const int half = len / 2;
            i += before(i + half - 1) ? half : 0;
            len -= half;
        }
        return i + before(i);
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
        std::vector<Coord> coords;
        coords.reserve(initial.size());
        for (const auto& p : initial) coords.push_back(p.first);
        auto [ids, points] = compress_with_values(coords);
        points_ = std::move(points);
        // 同一座標の値はソート順によらず入力順に合成する。
        std::vector<S> values(points_.size(), e());
        for (std::size_t j = 0; j < ids.size(); ++j) {
            const int i = ids[j];
            values[i] = op(std::move(values[i]), initial[j].second);
        }
        tree_ = Tree(values);
        build_index();
    }

    int size() const { return tree_.size(); }
    bool empty() const { return tree_.empty(); }
    void clear() { tree_ = Tree(size()); }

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
    void set(const Coord& x, S value) { set_by_id(id(x), std::move(value)); }
    void add(const Coord& x, S value) { add_by_id(id(x), std::move(value)); }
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
