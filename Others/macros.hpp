#ifndef macros_HPP
#define macros_HPP

#include <algorithm>
#include <cassert>
#include <functional>
#include <climits>
#include <cmath>
#include <queue>
#include <vector>

using ll = long long;
using lll = __int128_t;
using ld = long double;
#define newl '\n'
#define REF const auto&
#define INF 1000390039
#define LLINF 1000000039000000039
#define IMAX INT_MAX
#define IMIN INT_MIN
#define LLMAX LLONG_MAX
#define LLMIN LLONG_MIN
#define BIT(i) (1LL << (i))
#define PI acosl(-1)

// tbit は 0/1、bit は元の位置にビットを残したマスク値を返す。
template <class T, class K>
constexpr auto tbit(const T& n, K k) { return (n >> k) & 1; }
template <class T, class K>
constexpr auto bit(const T& n, K k) { return n & (1LL << k); }
template <class L, class X, class R>
constexpr bool inr(const L& l, const X& x, const R& r) { return l <= x && x < r; }
template <class L, class X, class R>
constexpr bool einr(const L& l, const X& x, const R& r) { return l <= x && x <= r; }

#define rep(i, a, b) for(int i = (a); i < (b); i++)
#define erep(i, a, b) for(int i = (a); i <= (b); i++)
#define rrep(i, a, b) for(int i = (a); i >= (b); i--)
#define repl(i, a, b) for(long long i = (a); i < (b); i++)
#define erepl(i, a, b) for(long long i = (a); i <= (b); i++)
#define rrepl(i, a, b) for(long long i = (a); i >= (b); i--)
#define all(x) (x).begin(), (x).end()
#define rall(x) (x).rbegin(), (x).rend()

// 非負の ll の部分マスクを降順に列挙する。マスク式は開始時に一度だけ評価する。
// 0 を含める場合は、0 - 1 のときだけ符号ビットが立つようにして終了する。
#define for_subset(sub, mask) \
    for (ll subset_mask_internal_##sub = (mask), sub = subset_mask_internal_##sub; \
         sub >= 0; sub = (sub - 1) & (subset_mask_internal_##sub | LLONG_MIN))
#define for_nonempty_subset(sub, mask) \
    for (ll subset_mask_internal_##sub = (mask), sub = subset_mask_internal_##sub; \
         sub > 0; sub = (sub - 1) & subset_mask_internal_##sub)
#define for_proper_subset(sub, mask) \
    for (ll subset_mask_internal_##sub = (mask), \
            sub = subset_mask_internal_##sub > 0 ? (subset_mask_internal_##sub - 1) & subset_mask_internal_##sub : -1; \
         sub >= 0; sub = (sub - 1) & (subset_mask_internal_##sub | LLONG_MIN))

namespace subset_loop_detail {
template <int Unroll, class F>
constexpr void enumerate(ll mask, F&& f) {
    if constexpr (Unroll <= 1) {
        for_subset(s, mask) f(ll(s));
    } else if (mask == 0) {
        f(0LL);
    } else {
        // 最下位の 1 を外し、上位の各部分集合につき「含む、含まない」の順に展開する。
        const ll low = mask & -mask;
        enumerate<Unroll / 2>(mask ^ low, [&](ll s) {
            f(s + low);
            f(ll(s));
        });
    }
}
} // namespace subset_loop_detail

// for_subset と同順。Unroll 個ずつ展開し、コールバックはコピーしない。
template <int Unroll = 4, class F>
constexpr void for_each_subset(ll mask, F&& f) {
    static_assert(1 <= Unroll && Unroll <= 32 && (Unroll & (Unroll - 1)) == 0,
                  "Unroll must be 1, 2, 4, 8, 16 or 32");
    if (mask < 0) return;
    // 下位 k ビットがすべて 1 のときは単純なカウントダウンでよい。
    if ((mask & (mask + 1ULL)) == 0) {
        for (ll s = mask; s >= 0; --s) f(ll(s));
    } else {
        subset_loop_detail::enumerate<Unroll>(mask, f);
    }
}

#define UNIQUE(v) (std::sort(all(v)), (v).erase(std::unique(all(v)), (v).end()))
#define pcnt(x) __builtin_popcount(x)
#define llpcnt(x) __builtin_popcountll(x)
// 1D
#define VC(name, type, ...) \
    std::vector<type> name( \
        __VA_ARGS__ \
    )
// 2D
#define VVC(name, type, a, ...) \
    std::vector<std::vector<type>> name( \
        (a), std::vector<type>( \
            __VA_ARGS__ \
        ) \
    )
// 3D
#define VVVC(name, type, a, b, ...) \
    std::vector<std::vector<std::vector<type>>> name( \
        (a), std::vector<std::vector<type>>( \
            (b), std::vector<type>( \
                __VA_ARGS__ \
            ) \
        ) \
    )
// 4D
#define VVVVC(name, type, a, b, c, ...) \
    std::vector<std::vector<std::vector<std::vector<type>>>> name( \
        (a), std::vector<std::vector<std::vector<type>>>( \
            (b), std::vector<std::vector<type>>( \
                (c), std::vector<type>( \
                    __VA_ARGS__ \
                ) \
            ) \
        ) \
    )
// 5D
#define VVVVVC(name, type, a, b, c, d, ...) \
    std::vector<std::vector<std::vector<std::vector<std::vector<type>>>>> name( \
        (a), std::vector<std::vector<std::vector<std::vector<type>>>>( \
            (b), std::vector<std::vector<std::vector<type>>>( \
                (c), std::vector<std::vector<type>>( \
                    (d), std::vector<type>( \
                        __VA_ARGS__ \
                    ) \
                ) \
            ) \
        ) \
    )
// 6D
#define VVVVVVC(name, type, a, b, c, d, e, ...) \
    std::vector<std::vector<std::vector<std::vector<std::vector<std::vector<type>>>>>> name( \
        (a), std::vector<std::vector<std::vector<std::vector<std::vector<type>>>>>( \
            (b), std::vector<std::vector<std::vector<std::vector<type>>>>( \
                (c), std::vector<std::vector<std::vector<type>>>( \
                    (d), std::vector<std::vector<type>>( \
                        (e), std::vector<type>( \
                            __VA_ARGS__ \
                        ) \
                    ) \
                ) \
            ) \
        ) \
    )
template <typename T, typename U = T>
int lwb(const std::vector<T>& vec, const U& x) {
    return static_cast<int>(std::lower_bound(all(vec), x) - vec.begin());
}
template <typename T, typename U = T>
int upb(const std::vector<T>& vec, const U& x) {
    return static_cast<int>(std::upper_bound(all(vec), x) - vec.begin());
}
template <typename T>
T max(const std::vector<T>& vec){ return *std::max_element(all(vec)); }
template <typename T>
T min(const std::vector<T>& vec){ return *std::min_element(all(vec)); }
template <typename T>
T rad(const T& x){ return x * PI/180; }
template <typename T>
using maxpq = std::priority_queue<T>;
template <typename T>
using minpq = std::priority_queue<T, std::vector<T>, std::greater<T>>;
// 最大値・最小値の更新
template <typename T1, typename T2>
bool chmax(T1 &a, const T2& b){
    if (a < b) { a = b; return 1; }
    return 0;
}
template <typename T1, typename T2>
bool chmin(T1 &a, const T2& b){
    if (a > b) { a = b; return 1; }
    return 0;
}
/**
 * @brief (dx, dy) を基準として、(x, y) の偏角を求める。
 * @remark 弧度法で、[0, 2π) の範囲で返す
 * @remark cw=true なら時計回り
 */
inline ld calc_arg(ld x, ld y, ld dx = 1, ld dy = 0, bool cw = false) {
    assert(x != 0 or y != 0);
    assert(dx != 0 or dy != 0);
    
    ld c = dx * y - dy * x; // 外積
    ld d = dx * x + dy * y; // 内積
    ld theta = atan2l(cw ? -c : c, d);
    if (theta < 0) {
        theta += 2.0L * PI;
    }
    return theta;
}
inline __int128 cross(__int128 x1, __int128 y1, __int128 x2, __int128 y2) { return x1 * y2 - y1 * x2; }
inline bool is_clockwise(__int128 x1, __int128 y1, __int128 x2, __int128 y2) { return cross(x1, y1, x2, y2) < 0; }
inline bool is_counter_clockwise(__int128 x1, __int128 y1, __int128 x2, __int128 y2) { return cross(x1, y1, x2, y2) > 0; }
inline bool is_collinear(__int128 x1, __int128 y1, __int128 x2, __int128 y2) { return cross(x1, y1, x2, y2) == 0; }
/**
 * @brief 弧度法 -> 度数法
 */
inline ld rad_to_deg(ld rad) {
    return rad * 180.0L / PI;
}
/**
 * @brief 度数法 -> 弧度法
 */
inline ld deg_to_rad(ld deg) {
    return deg * PI / 180.0L;
}

const int di4[4] = {0, -1, 0, 1};
const int dj4[4] = {1, 0, -1, 0};
const int di8[8] = {0, -1, -1, -1, 0, 1, 1, 1};
const int dj8[8] = {1, 1, 0, -1, -1, -1, 0, 1};

inline bool out_of_grid(const int& i, const int& j, const int& h, const int& w){
    if(i < 0 || j < 0 || i >= h || j >= w) return true;
    return false;
}

#endif // macros_HPP
