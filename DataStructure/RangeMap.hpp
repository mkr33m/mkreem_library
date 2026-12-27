#ifndef MKREEM_RANGE_MAP_HPP
#define MKREEM_RANGE_MAP_HPP

#include <cassert>
#include <iterator>
#include <limits>
#include <map>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// [0,n) を同じ色の極大な半開区間に分割。空間は区間数に比例する。
template<class Color, class Index = long long>
class RangeMap {
    static_assert(std::numeric_limits<Index>::is_integer && !std::is_same_v<Index, bool>);
    using Segments = std::map<Index, Color>;
    using It = typename Segments::iterator;
    Index n{};
    Segments starts;
    std::map<Color, Index> lengths;

    static bool equal(const Color& a, const Color& b) {
        return !(a < b) && !(b < a);
    }
    It split(Index i) {
        if (i == n) return starts.end();
        It next = starts.upper_bound(i);
        It prev = std::prev(next);
        return prev->first == i ? prev : starts.emplace_hint(next, i, prev->second);
    }
    static Index checked_size(std::size_t size) {
        if (size > static_cast<std::size_t>((std::numeric_limits<Index>::max)()))
            throw std::length_error("RangeMap: size");
        return Index(size);
    }
public:
    struct Interval { Index l, r; Color color; };

    RangeMap() = default;
    RangeMap(Index size, const Color& initial) : n(size) {
        if constexpr (std::numeric_limits<Index>::is_signed)
            if (n < 0) throw std::invalid_argument("RangeMap: negative size");
        if (n) {
            starts.emplace(0, initial);
            lengths.emplace(initial, n);
        }
    }
    explicit RangeMap(const std::vector<Color>& a) : n(checked_size(a.size())) {
        for (Index i = 0, j; i < n; i = j) {
            j = i + 1;
            while (j < n && equal(a[i], a[j])) ++j;
            starts.emplace_hint(starts.end(), i, a[i]);
            lengths[a[i]] += j - i;
        }
    }

    Index size() const { return n; }
    bool empty() const { return !n; }
    std::size_t interval_count() const { return starts.size(); }
    Color get(Index i) const {
        assert(0 <= i && i < n);
        return std::prev(starts.upper_bound(i))->second;
    }
    Interval interval(Index i) const {
        assert(0 <= i && i < n);
        auto right = starts.upper_bound(i);
        auto left = std::prev(right);
        return {left->first, right == starts.end() ? n : right->first, left->second};
    }
    Index count(const Color& color) const {
        auto it = lengths.find(color);
        return it == lengths.end() ? Index(0) : it->second;
    }
    template<class F>
    void for_each(F&& visit) const {
        for (auto it = starts.begin(); it != starts.end(); ++it) {
            auto next = std::next(it);
            visit(it->first, next == starts.end() ? n : next->first, it->second);
        }
    }

    // 色が変わった部分のみを左から notify(l,r,old_color) で報告。
    // コールバックはこの構造を操作せず、例外を送出しないものとする。
    template<class F>
    Index assign(Index l, Index r, Color color, F&& notify) {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return 0;
        auto next = starts.upper_bound(l);
        if ((next == starts.end() || next->first >= r) && equal(std::prev(next)->second, color))
            return 0;
        auto end = split(r);
        auto first = split(l);
        Index changed = 0;
        for (auto it = first; it != end; ++it) {
            if (equal(it->second, color)) continue;
            auto after = std::next(it);
            Index b = after == starts.end() ? n : after->first;
            Index len = b - it->first;
            notify(Index(it->first), Index(b), static_cast<const Color&>(it->second));
            auto old = lengths.find(it->second);
            old->second -= len;
            if (!old->second) lengths.erase(old);
            changed += len;
        }
        lengths[color] += changed;
        starts.erase(std::next(first), end);
        if (end != starts.end() && equal(end->second, color)) starts.erase(end);
        if (first != starts.begin() && equal(std::prev(first)->second, color)) starts.erase(first);
        else first->second = std::move(color);
        return changed;
    }
    Index assign(Index l, Index r, Color color) {
        return assign(l, r, std::move(color), [](Index, Index, const Color&) {});
    }
};

#endif // MKREEM_RANGE_MAP_HPP
