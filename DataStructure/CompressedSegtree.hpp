#ifndef CompressedSegtree_HPP
#define CompressedSegtree_HPP

#include <cassert>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../Algorithm/Compression.hpp"
#include "Segtree.hpp"
#include "detail/SegtreeCoordinateIndex.hpp"

// 更新する座標だけを登録する。ID は座標の昇順。op は非可換でもよい。
template <class S, auto op, auto e, class Coord = long long>
class CompressedSegtree {
    using Tree = Segtree<S, op, e>;
    std::vector<Coord> points_;
    Tree tree_;
    segtree_detail::CoordinateIndex<Coord> index_;

    static void check_size(std::size_t n) {
        if (n > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::length_error("CompressedSegtree: too many points");
    }

public:
    CompressedSegtree() = default;

    explicit CompressedSegtree(std::vector<Coord> coords) : points_(std::move(coords)) {
        compression_detail::normalize(points_);
        check_size(points_.size());
        if (points_.size() < points_.capacity() / 2) points_.shrink_to_fit();
        tree_ = Tree(static_cast<int>(points_.size()));
        index_.build(points_);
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
        index_.build(points_);
    }

    int size() const { return tree_.size(); }
    bool empty() const { return tree_.empty(); }
    void clear() { tree_.clear(); }

    int lower_bound(const Coord& x) const { return index_.bound(points_, x); }
    int upper_bound(const Coord& x) const { return index_.template bound<true>(points_, x); }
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
    void set(const Coord& x, S value) { set_by_id(index_.registered_id(points_, x), std::move(value)); }
    void add(const Coord& x, S value) { add_by_id(index_.registered_id(points_, x), std::move(value)); }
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
