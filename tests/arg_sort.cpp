#include "../Geometry/ArgSort.hpp"
#include "../Geometry/geometry_integer.hpp"

#include <cassert>
#include <climits>
#include <iostream>
#include <random>

namespace {

using P = std::pair<long long, long long>;
using Points = std::vector<P>;
using V = std::pair<__int128, __int128>;
using U = unsigned __int128;

U magnitude(__int128 x) { return x < 0 ? -x : x; }

// 軸と象限を交互に番号付けし、象限内では傾きの絶対値を比較する。
int sector(V a) {
    auto [x, y] = a;
    if (!y) return x > 0 ? 0 : 4;
    if (!x) return y > 0 ? 2 : 6;
    if (y > 0) return x > 0 ? 1 : 3;
    return x > 0 ? 7 : 5;
}

bool before(V a, V b) {
    int i = sector(a), j = sector(b);
    if (i != j) return i < j;
    U l = magnitude(a.second) * magnitude(b.first);
    U r = magnitude(b.second) * magnitude(a.first);
    return i == 1 || i == 5 ? l < r : l > r;
}

struct Reference {
    P center, start;
    bool cw, atan;
    ArgTie tie;

    V offset(P p) const {
        return {__int128(p.first) - center.first, __int128(p.second) - center.second};
    }

    bool operator()(P p, P q) const {
        V a = offset(p), b = offset(q);
        auto norm = [](V v) { return std::max(magnitude(v.first), magnitude(v.second)); };
        auto da = norm(a), db = norm(b);
        if (atan) {
            if (!da) a = {1, 0};
            if (!db) b = {1, 0};
            if ((a.second < 0) != (b.second < 0)) return a.second < 0;
        } else {
            if (!da || !db) return da < db;
            auto wrap = [&](V u) { return cw ? before(start, u) : before(u, start); };
            if (wrap(a) != wrap(b)) return !wrap(a);
        }
        if (before(a, b) || before(b, a)) return cw ? before(b, a) : before(a, b);
        if (tie == ArgTie::None) return false;
        return tie == ArgTie::NearFirst ? da < db : da > db;
    }
};

void check(const Points& input, Reference ref) {
    ArgOrder opt = ref.atan ? ArgOrder::atan2(ref.center, ref.tie)
                            : ArgOrder(ref.center, ref.start, ref.cw, ref.tie);
    int n = int(input.size());
    Points expected = input, stable = input;
    std::stable_sort(expected.begin(), expected.end(), ref);
    stable_arg_sort(stable, opt);
    assert(stable == expected);
    auto ids = arg_sort_index(input, opt);
    assert(int(ids.size()) == n);
    for (int i = 0; i < n; ++i) {
        assert(0 <= ids[i] && ids[i] < n && input[ids[i]] == expected[i]);
        if (i && !ref(expected[i - 1], expected[i])) assert(ids[i - 1] < ids[i]);
    }

    auto v = arg_sorted(input, opt);
    assert(is_arg_sorted(input, opt) == std::is_sorted(input.begin(), input.end(), ref));
    assert(is_arg_sorted(v, opt));
    for (int i = 0; i < n; ++i) assert(!ref(v[i], expected[i]) && !ref(expected[i], v[i]));
    Points original = input, permutation = v;
    std::sort(original.begin(), original.end());
    std::sort(permutation.begin(), permutation.end());
    assert(original == permutation);

    ref.tie = ArgTie::None;
    std::vector<std::pair<int, int>> groups;
    Points reps;
    for (int i = 0; i < n; ++i) {
        if (i == 0 || ref(v[i - 1], v[i])) {
            groups.emplace_back(i, i);
            reps.push_back(v[i]);
        }
        ++groups.back().second;
    }
    assert(arg_group(v, opt) == groups);
    auto check_search = [&](P q) {
        int l = 0, r = 0;
        for (P p : v) {
            l += ref(p, q);
            r += !ref(q, p);
        }
        assert(arg_lower_bound(v, q, opt) == l);
        assert(arg_upper_bound(v, q, opt) == r);
        assert(arg_equal_range(v, q, opt) == std::make_pair(l, r));
    };
    check_search(ref.center);
    check_search({7, -5});
    for (P q : v) check_search(q);
    arg_unique(v, opt);
    assert(v == reps);
}

template <int dx, int dy, bool cw, class T>
void check_axis() {
    using Q = std::pair<T, T>;
    constexpr T lo = std::numeric_limits<T>::min(), hi = std::numeric_limits<T>::max();
    std::vector<T> values = {lo, lo + 1, -2, -1, 0, 1, 2, hi - 1, hi};
    std::vector<Q> v;
    for (T x : values) for (T y : values) v.emplace_back(x, y);
    Reference ref{{0, 0}, {dx, dy}, cw, false, ArgTie::None};
    for (auto a : v) for (auto b : v) {
        assert((argcmp<dx, dy, cw>(a, b) == ref(a, b)));
        bool nonzero = a != Q{} && b != Q{};
        V opposite{-__int128(b.first), -__int128(b.second)};
        assert(same_direction(a, b) == (nonzero && !ref(a, b) && !ref(b, a)));
        assert(opposite_direction(a, b) == (nonzero && !before(a, opposite) && !before(opposite, a)));
    }
    auto old_api = v;
    std::sort(old_api.begin(), old_api.end(), argcmp<dx, dy, cw, T>);
    assert(std::is_sorted(old_api.begin(), old_api.end(), ref));
    arg_sort<dx, dy, cw>(v);
    assert(std::is_sorted(v.begin(), v.end(), ref));
    assert((is_arg_sorted<dx, dy, cw>(v)));
    auto groups = arg_group<dx, dy, cw>(v);
    for (auto g : groups) assert((arg_equal_range<dx, dy, cw>(v, v[g.first]) == g));
    arg_unique<dx, dy, cw>(v);
    assert(v.size() == groups.size());
}

template <class T>
void check_axes() {
    check_axis<1, 0, false, T>();
    check_axis<0, 1, false, T>();
    check_axis<-1, 0, false, T>();
    check_axis<0, -1, false, T>();
    check_axis<1, 0, true, T>();
    check_axis<0, 1, true, T>();
    check_axis<-1, 0, true, T>();
    check_axis<0, -1, true, T>();
    check_axis<3, -2, true, T>();
}

void examples() {
    using Q = std::pair<int, int>;
    std::vector<Q> v = { {0, -1}, {-1, 0}, {0, 1}, {1, 0} };
    std::sort(v.begin(), v.end(), argcmp<1, 0, false, int>);
    assert((v == std::vector<Q>{ {1, 0}, {0, 1}, {-1, 0}, {0, -1} }));
    v = { {0, 0}, {3, 0}, {0, -1}, {-1, 0}, {1, 0}, {0, 1}, {0, 0} };
    auto sorted = arg_sorted(v);
    assert(is_arg_sorted(sorted));
    assert(arg_equal_range(sorted, {4, 0}) == std::make_pair(2, 4));
    assert((arg_sort_index(v) == std::vector<int>{0, 6, 1, 4, 5, 3, 2}));
    stable_arg_sort(v);
    assert(v[2] == Q(3, 0) && v[3] == Q(1, 0));
    arg_sort(v, ArgTie::NearFirst);
    assert(v[2] == Q(1, 0) && v[3] == Q(3, 0));
    arg_sort_atan2(v);
    assert(v.front() == Q(0, -1) && v.back() == Q(-1, 0));
    assert(arg_equal_range(v, {0, 0}, ArgOrder::atan2()) == std::make_pair(1, 5));

    using namespace geom_int;
    Polygon p = { {1, 2}, {2, 2}, {1, 3}, {0, 1}, {3, 4}, {2, 3} };
    Point c{1, 2}, d{1, 1};
    ArgOrder opt(c, d, true, ArgTie::FarFirst);
    arg_sort(p, opt);
    assert((p == Polygon{ {1, 2}, {3, 4}, {2, 3}, {2, 2}, {0, 1}, {1, 3} }));
    assert(arg_equal_range(p, {4, 5}, opt) == std::make_pair(1, 3));
    assert(same_direction(p[1], Point{6, 8}) && opposite_direction(p[1], Point{-3, -4}));
    bool rejected = false;
    try { ArgOrder invalid({0, 0}, {0, 0}); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    using U64 = unsigned long long;
    std::vector<std::pair<U64, U64>> u = { {0, 1}, {ULLONG_MAX, ULLONG_MAX - 1}, {1, 0} };
    arg_sort(u);
    assert(u[0].first == 1 && u[1].first == ULLONG_MAX && u[2].first == 0);
}

void check_centers() {
    Points special = { {LLONG_MIN, LLONG_MIN}, {LLONG_MAX, LLONG_MAX}, {LLONG_MIN, LLONG_MAX},
                       {LLONG_MAX, LLONG_MIN}, {LLONG_MAX - 1, LLONG_MAX}, {LLONG_MAX, LLONG_MAX - 1},
                       {0, 0}, {2, 2}, {1, 1}, {-1, -1}, {0, 1}, {1, 0}, {0, -1}, {-1, 0}, {0, 0} };
    for (P c : special) for (P d : special) {
        if (d == P{}) continue;
        for (auto tie : {ArgTie::None, ArgTie::NearFirst, ArgTie::FarFirst}) {
            check(special, {c, d, false, false, tie});
            check(special, {c, d, true, false, tie});
            check(special, {c, d, false, true, tie});
        }
    }
    std::mt19937_64 rng(12345678);
    std::uniform_int_distribution<long long> full(LLONG_MIN, LLONG_MAX);
    for (int i = 0; i < 2000; ++i) {
        auto coord = [&]() { return i % 2 ? full(rng) : static_cast<long long>(rng() % 9) - 4; };
        P c = i % 5 ? P{coord(), coord()} : P{};
        P d{coord(), coord()};
        if (d == P{}) d = {0, -1};
        Points v(rng() % 35);
        for (auto& p : v) p = rng() % 6 ? P{coord(), coord()} : c;
        check(v, {c, d, i % 4 != 0 && bool(rng() % 2), i % 4 == 0, ArgTie(rng() % 3)});
    }
    check({}, {{0, 0}, {1, 0}, false, false, ArgTie::None});
    check(Points(30, {0, 0}), {{0, 0}, {1, 0}, false, false, ArgTie::None});
}

} // namespace

int main() {
    examples();
    check_axes<int>();
    check_axes<long long>();
    check_centers();
    std::cout << "ArgSort boundary, direction, stability, search, group and random checks passed.\n";
}
