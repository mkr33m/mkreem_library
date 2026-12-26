#ifndef ArgSort_HPP
#define ArgSort_HPP

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

enum class ArgTie { None, NearFirst, FarFirst };

namespace arg_sort_detail {

using Wide = __int128;
using UWide = unsigned __int128;

template <class T>
struct Vec {
    T x, y;

    bool zero() const { return (x | y) == 0; }

    // 同じ半直線上ではマンハッタン距離の大小がユークリッド距離と一致する。
    Wide length() const {
        return (x < 0 ? -Wide(x) : Wide(x)) + (y < 0 ? -Wide(y) : Wide(y));
    }
};

template <class P>
auto vec(const P& p) {
    auto [x, y] = p;
    using T = decltype(x);
    static_assert(std::is_same_v<T, decltype(y)> && std::numeric_limits<T>::is_integer
                  && sizeof(T) <= 8, "use two integer coordinates of the same type (up to 64 bits)");
    return Vec<T>{x, y};
}

// 中心との差は最大 2^64-1。符号を先に比べ、絶対値の積だけを unsigned 128 bit で計算する。
inline bool product_greater(Wide a, Wide b, Wide c, Wide d) {
    auto sign = [](Wide x) { return (x > 0) - (x < 0); };
    int s = sign(a) * sign(b), t = sign(c) * sign(d);
    if (s != t) return s > t;
    auto mag = [](Wide x) { return x < 0 ? -UWide(x) : UWide(x); };
    UWide l = mag(a) * mag(b), r = mag(c) * mag(d);
    return s < 0 ? l < r : l > r;
}

template <class T>
bool positive_cross(Vec<T> a, Vec<T> b) {
    if constexpr (std::is_same_v<T, Wide>) {
        return product_greater(a.x, b.y, a.y, b.x);
    } else {
        using S = std::conditional_t<(sizeof(T) <= 4), std::int64_t, Wide>;
        using U = std::conditional_t<(sizeof(T) <= 4), std::uint64_t, UWide>;
        using W = std::conditional_t<std::numeric_limits<T>::is_signed, S, U>;
        return W(a.x) * b.y > W(a.y) * b.x;
    }
}

// 基準方向は前半、逆向きは後半に含める。座標自体を反転させない。
template <class T>
bool first_half(Vec<T> v, long long dx, long long dy, bool cw) {
    if (dy == 0) return v.y == 0 ? (dx > 0) == (v.x > 0) : ((dx > 0) != cw) == (v.y > 0);
    if (dx == 0) return v.x == 0 ? (dy > 0) == (v.y > 0) : ((dy < 0) != cw) == (v.x > 0);
    // |方向成分| <= 2^63、|座標差| <= 2^64-1 なので、各積は signed 128 bit に収まる。
    Wide l = Wide(dx) * v.y, r = Wide(dy) * v.x;
    if (l == r) return (dx > 0) == (v.x > 0);
    return cw ? l < r : l > r;
}

template <class T>
bool within_half(Vec<T> a, Vec<T> b, bool cw, ArgTie tie) {
    if (cw ? positive_cross(b, a) : positive_cross(a, b)) return true;
    if (tie == ArgTie::None || (cw ? positive_cross(a, b) : positive_cross(b, a))) return false;
    return tie == ArgTie::NearFirst ? a.length() < b.length() : a.length() > b.length();
}

template <class T>
bool angle_less(Vec<T> a, Vec<T> b, long long dx, long long dy, bool cw, ArgTie tie, bool atan2_order) {
    if (atan2_order) {
        auto part = [](Vec<T> v) { return v.y < 0 ? -1 : (v.y == 0 && v.x >= 0 ? 0 : 1); };
        if (part(a) != part(b)) return part(a) < part(b);
    } else {
        if (a.zero() || b.zero()) return a.zero() && !b.zero();
        bool ha = first_half(a, dx, dy, cw), hb = first_half(b, dx, dy, cw);
        if (ha != hb) return ha;
    }
    return within_half(a, b, cw, tie);
}

} // namespace arg_sort_detail

// 関数ポインタとして渡せる従来のシグネチャを維持する。
template <int dx = 1, int dy = 0, bool cw = false, typename T = long long>
bool argcmp(const std::pair<T, T> a, const std::pair<T, T> b) {
    static_assert(dx != 0 || dy != 0, "the starting direction must be nonzero");
    using arg_sort_detail::Vec;
    const Vec<T> u{a.first, a.second}, v{b.first, b.second};
    if (u.zero() || v.zero()) return u.zero() && !v.zero();
    const bool ha = arg_sort_detail::first_half(u, dx, dy, cw);
    const bool hb = arg_sort_detail::first_half(v, dx, dy, cw);
    if (ha != hb) return ha;
    return cw ? positive_cross(v, u) : positive_cross(u, v);
}

class ArgOrder {
    using Wide = arg_sort_detail::Wide;
    using Point = std::pair<long long, long long>;
    Point center_, direction_;
    bool cw_, atan2_ = false;
    ArgTie tie_;

    template <class P>
    static Point point(const P& p) {
        auto v = arg_sort_detail::vec(p);
        if (Wide(v.x) > std::numeric_limits<long long>::max() ||
            Wide(v.y) > std::numeric_limits<long long>::max())
            throw std::out_of_range("ArgOrder: center and direction must fit in signed 64 bits");
        return {v.x, v.y};
    }

    template <class P>
    auto offset(const P& p) const {
        auto a = arg_sort_detail::vec(p);
        Wide x = Wide(a.x) - center_.first, y = Wide(a.y) - center_.second;
        if constexpr (!std::numeric_limits<decltype(a.x)>::is_signed && sizeof(a.x) == 8) {
            if (x > std::numeric_limits<std::uint64_t>::max() || y > std::numeric_limits<std::uint64_t>::max())
                throw std::out_of_range("ArgOrder: coordinate difference exceeds 64 magnitude bits");
        }
        return arg_sort_detail::Vec<Wide>{x, y};
    }

    template <class P, class Project>
    void partition_sort(std::vector<P>& v, Project project) const {
        using namespace arg_sort_detail;
        auto first = v.begin(), last = v.end();
        auto by_cross = [&](const P& a, const P& b) { return positive_cross(project(a), project(b)); };
        if (atan2_) {
            auto m = std::partition(first, last, [&](const P& p) { return project(p).y < 0; });
            auto n = std::partition(m, last, [&](const P& p) {
                auto a = project(p);
                return a.y == 0 && a.x >= 0;
            });
            std::sort(first, m, by_cross);
            std::sort(n, last, by_cross);
            return;
        }
        auto m = std::partition(first, last, [&](const P& p) { return project(p).zero(); });
        auto n = std::partition(m, last, [&](const P& p) {
            return first_half(project(p), direction_.first, direction_.second, cw_);
        });
        if (cw_) {
            std::sort(std::make_reverse_iterator(n), std::make_reverse_iterator(m), by_cross);
            std::sort(v.rbegin(), std::make_reverse_iterator(n), by_cross);
        } else {
            std::sort(m, n, by_cross);
            std::sort(n, last, by_cross);
        }
    }

public:
    template <class P = Point, class D = Point>
    explicit ArgOrder(const P& center = {0, 0}, const D& direction = {1, 0},
                      bool clockwise = false, ArgTie tie = ArgTie::None)
        : center_(point(center)), direction_(point(direction)), cw_(clockwise), tie_(tie) {
        if (direction_ == Point{0, 0}) throw std::invalid_argument("ArgOrder: zero direction");
    }

    // (-pi, pi]。中心と正の x 軸を同じ偏角 0 とする。
    template <class P = Point>
    static ArgOrder atan2(const P& center = {0, 0}, ArgTie tie = ArgTie::None) {
        ArgOrder order(center, {1, 0}, false, tie);
        order.atan2_ = true;
        return order;
    }

    ArgOrder by_angle() const {
        ArgOrder order = *this;
        order.tie_ = ArgTie::None;
        return order;
    }

    template <class P>
    bool operator()(const P& a, const P& b) const {
        using namespace arg_sort_detail;
        auto cmp = [&](auto u, auto v) {
            return arg_sort_detail::angle_less(u, v, direction_.first, direction_.second, cw_, tie_, atan2_);
        };
        if (center_ == Point{0, 0}) return cmp(vec(a), vec(b));
        return cmp(offset(a), offset(b));
    }

    template <class P>
    void sort(std::vector<P>& v) const {
        if (std::is_sorted(v.begin(), v.end(), *this)) return;
        if (tie_ != ArgTie::None) {
            std::sort(v.begin(), v.end(), *this);
        } else if (center_ == Point{0, 0}) {
            partition_sort(v, [](const P& p) { return arg_sort_detail::vec(p); });
        } else {
            // 中心差を Wide のまま検査し、1 成分でも範囲外なら全点を従来どおり扱う。
            using S = std::int64_t;
            constexpr Wide lo = std::numeric_limits<S>::min(), hi = std::numeric_limits<S>::max();
            for (const P& p : v) {
                auto [x, y] = offset(p);
                if (x < lo || x > hi || y < lo || y > hi) {
                    partition_sort(v, [&](const P& q) { return offset(q); });
                    return;
                }
            }
            // Vec<S> の positive_cross は乗算前に signed 128 bit に拡張して各積を比べる。
            partition_sort(v, [&](const P& p) {
                auto [x, y] = offset(p);
                return arg_sort_detail::Vec<S>{S(x), S(y)};
            });
        }
    }
};

namespace arg_sort_detail {

template <int dx, int dy, bool cw>
ArgOrder order(ArgTie tie) {
    static_assert(dx != 0 || dy != 0, "the starting direction must be nonzero");
    return ArgOrder({0, 0}, {dx, dy}, cw, tie);
}

template <int dx, int dy, bool cw>
ArgOrder order(ArgOrder cmp) {
    static_assert(dx == 1 && dy == 0 && !cw, "specify the direction only once");
    return cmp;
}

inline int checked_size(std::size_t n) {
    if (n > std::size_t(std::numeric_limits<int>::max()))
        throw std::length_error("ArgSort: index does not fit in int");
    return static_cast<int>(n);
}

template <class P>
int direction(const P& a, const P& b) {
    auto u = vec(a), v = vec(b);
    if (u.zero() || v.zero() || positive_cross(u, v) || positive_cross(v, u)) return 0;
    return (u.x < 0) == (v.x < 0) && (u.y < 0) == (v.y < 0) ? 1 : -1;
}

} // namespace arg_sort_detail

template <class P>
bool same_direction(const P& a, const P& b) {
    return arg_sort_detail::direction(a, b) == 1;
}

template <class P>
bool opposite_direction(const P& a, const P& b) {
    return arg_sort_detail::direction(a, b) == -1;
}

// 最後の引数は同偏角時の処理 (ArgTie) または中心・方向を含む ArgOrder。
template <int dx = 1, int dy = 0, bool cw = false, class P, class Order = ArgTie>
void arg_sort(std::vector<P>& v, Order opt = {}) {
    arg_sort_detail::order<dx, dy, cw>(opt).sort(v);
}

template <int dx = 1, int dy = 0, bool cw = false, class P, class Order = ArgTie>
std::vector<P> arg_sorted(std::vector<P> v, Order opt = {}) {
    arg_sort<dx, dy, cw>(v, opt);
    return v;
}

template <int dx = 1, int dy = 0, bool cw = false, class P, class Order = ArgTie>
void stable_arg_sort(std::vector<P>& v, Order opt = {}) {
    std::stable_sort(v.begin(), v.end(), arg_sort_detail::order<dx, dy, cw>(opt));
}

template <int dx = 1, int dy = 0, bool cw = false, class P, class Order = ArgTie>
std::vector<int> arg_sort_index(const std::vector<P>& v, Order opt = {}) {
    auto cmp = arg_sort_detail::order<dx, dy, cw>(opt);
    std::vector<int> idx(arg_sort_detail::checked_size(v.size()));
    std::iota(idx.begin(), idx.end(), 0);
    std::stable_sort(idx.begin(), idx.end(), [&](int a, int b) { return cmp(v[a], v[b]); });
    return idx;
}

template <int dx = 1, int dy = 0, bool cw = false, class P, class Order = ArgTie>
bool is_arg_sorted(const std::vector<P>& v, Order opt = {}) {
    return std::is_sorted(v.begin(), v.end(), arg_sort_detail::order<dx, dy, cw>(opt));
}

template <class P>
void arg_sort_atan2(std::vector<P>& v) {
    arg_sort(v, ArgOrder::atan2());
}

// 以下は同じ順序でソート済みの列が対象。距離の指定を外し、偏角だけで区切る。
template <int dx = 1, int dy = 0, bool cw = false, class P, class Order = ArgTie>
int arg_lower_bound(const std::vector<P>& v, const P& a, Order opt = {}) {
    auto cmp = arg_sort_detail::order<dx, dy, cw>(opt).by_angle();
    return arg_sort_detail::checked_size(std::lower_bound(v.begin(), v.end(), a, cmp) - v.begin());
}

template <int dx = 1, int dy = 0, bool cw = false, class P, class Order = ArgTie>
int arg_upper_bound(const std::vector<P>& v, const P& a, Order opt = {}) {
    auto cmp = arg_sort_detail::order<dx, dy, cw>(opt).by_angle();
    return arg_sort_detail::checked_size(std::upper_bound(v.begin(), v.end(), a, cmp) - v.begin());
}

template <int dx = 1, int dy = 0, bool cw = false, class P, class Order = ArgTie>
std::pair<int, int> arg_equal_range(const std::vector<P>& v, const P& a, Order opt = {}) {
    return {arg_lower_bound<dx, dy, cw>(v, a, opt), arg_upper_bound<dx, dy, cw>(v, a, opt)};
}

template <int dx = 1, int dy = 0, bool cw = false, class P, class Order = ArgTie>
void arg_unique(std::vector<P>& v, Order opt = {}) {
    auto cmp = arg_sort_detail::order<dx, dy, cw>(opt).by_angle();
    v.erase(std::unique(v.begin(), v.end(), [&](const P& a, const P& b) {
        return !cmp(a, b) && !cmp(b, a);
    }), v.end());
}

template <int dx = 1, int dy = 0, bool cw = false, class P, class Order = ArgTie>
std::vector<std::pair<int, int>> arg_group(const std::vector<P>& v, Order opt = {}) {
    auto cmp = arg_sort_detail::order<dx, dy, cw>(opt).by_angle();
    std::vector<std::pair<int, int>> groups;
    int n = arg_sort_detail::checked_size(v.size());
    for (int l = 0; l < n; ) {
        int r = l + 1;
        while (r < n && !cmp(v[l], v[r])) ++r;
        groups.emplace_back(l, r);
        l = r;
    }
    return groups;
}

#endif // ArgSort_HPP
