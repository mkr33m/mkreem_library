#ifndef ConvexHullTrick_HPP
#define ConvexHullTrick_HPP

#include "detail/LineEnvelope.hpp"
#include <deque>
#include <optional>

// 傾き単調の直線追加。x が増えるときに最適になる順に並べる。
template<class T = long long, bool Minimize = true>
class ConvexHullTrick {
    using Traits = line_envelope_detail::Traits<T, Minimize>;
    using Line = typename Traits::Line;
    using Wide = typename Traits::Wide;
    using UWide = __uint128_t;

    std::deque<Line> hull;
    int inserted = 0;

    static bool before(T a, T b) { return Minimize ? a > b : a < b; }
    // 2 個の差の積は絶対値が最大 (2^64-1)^2 なので符号を分離する。
    static int compare_products(Wide a, Wide b, Wide c, Wide d) {
        const UWide x = UWide(a < 0 ? -a : a) * UWide(b < 0 ? -b : b);
        const UWide y = UWide(c < 0 ? -c : c) * UWide(d < 0 ? -d : d);
        const bool neg_x = x && ((a < 0) != (b < 0));
        const bool neg_y = y && ((c < 0) != (d < 0));
        if (neg_x != neg_y) return neg_x ? -1 : 1;
        const int cmp = (x > y) - (x < y);
        return neg_x ? -cmp : cmp;
    }
    static bool redundant(const Line& p, const Line& q, const Line& r) {
        // 交点(p, q) >= 交点(q, r)。等しいときは交点だけで勝つ ID を残す。
        int cmp = compare_products(Wide(q.b) - p.b, Wide(q.a) - r.a,
                                   Wide(r.b) - q.b, Wide(p.a) - q.a);
        return cmp > 0 || (cmp == 0 && (q.id >= p.id || q.id >= r.id));
    }

public:
    using Answer = typename Traits::Answer;

    bool empty() const { return hull.empty(); }
    int size() const { return int(hull.size()); }
    void clear() { hull.clear(); inserted = 0; }

    // 傾きは非減少・非増加のどちらでもよい。両端の外側への追加も可。
    int add_line(T a, T b, int id = -1) {
        if (!empty() && before(hull.front().a, a) && before(a, hull.back().a))
            throw std::invalid_argument("ConvexHullTrick: non-monotone slope");
        Line f{a, b, Traits::issue_id(inserted, id)};
        if (!empty() && hull.front().a == a) {
            if (!Traits::better(f, hull.front(), 0)) return f.id;
            hull.pop_front();
        } else if (!empty() && hull.back().a == a) {
            if (!Traits::better(f, hull.back(), 0)) return f.id;
            hull.pop_back();
        }
        if (!empty() && before(a, hull.front().a)) {
            while (size() >= 2 && redundant(f, hull[0], hull[1])) hull.pop_front();
            hull.push_front(f);
        } else {
            while (size() >= 2 && redundant(hull[size() - 2], hull.back(), f)) hull.pop_back();
            hull.push_back(f);
        }
        return f.id;
    }

    // 任意順の x に二分探索。値が同じなら小さい ID。
    std::optional<Answer> query(T x) const {
        if (empty()) return std::nullopt;
        int l = 0, r = size() - 1;
        while (l < r) {
            int m = l + (r - l) / 2;
            if (Traits::better(hull[m + 1], hull[m], x)) l = m + 1;
            else r = m;
        }
        return hull[l].eval(x);
    }

    // これ以降の問い合わせも同じ方向に限る。不要になった直線を破棄する。
    std::optional<Answer> query_increasing(T x) {
        if (empty()) return std::nullopt;
        while (size() >= 2 && Traits::better(hull[1], hull.front(), x)) hull.pop_front();
        return hull.front().eval(x);
    }
    std::optional<Answer> query_decreasing(T x) {
        if (empty()) return std::nullopt;
        while (size() >= 2 && Traits::better(hull[size() - 2], hull.back(), x)) hull.pop_back();
        return hull.back().eval(x);
    }
};

#endif // ConvexHullTrick_HPP
