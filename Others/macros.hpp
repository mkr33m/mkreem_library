#ifndef macros_HPP
#define macros_HPP

#include <cassert>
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
#define LLMAX LONG_LONG_MAX
#define LLMIN LONG_LONG_MIN
#define BIT(i) (1LL << (i))
#define tbit(n, k) ((n >> k) & 1) // nの（上から）kビット目
#define bit(n, k) (n & (1LL << (k))) // nの（下から）kビット目
#define PI acosl(-1)
#define inr(l, x, r) (l <= x && x < r)
#define einr(l, x, r) (l <= x && x <= r)
#define rep(i, a, b) for(int i = (a); i < (b); i++)
#define erep(i, a, b) for(int i = (a); i <= (b); i++)
#define rrep(i, a, b) for(int i = (a); i >= (b); i--)
#define repl(i, a, b) for(long long i = (a); i < (b); i++)
#define erepl(i, a, b) for(long long i = (a); i <= (b); i++)
#define rrepl(i, a, b) for(long long i = (a); i >= (b); i--)
#define all(x) (x).begin(), (x).end()
#define rall(x) (x).rbegin(), (x).rend()
#define for_subset(sub, bit) for (ll sub = (bit); sub >= 0; sub = (sub == 0 ? -1 : (sub - 1) & (bit)))
#define UNIQUE(v) (std::sort(all(v)), (v).erase(std::unique(all(v)), (v).end()))
#define pcnt(x) __builtin_popcount(x)
#define llpcnt(x) __builtin_popcountll(x)
// 1D
#define VC(name, type, ...) \
    vector<type> name( \
        __VA_ARGS__ \
    )
// 2D
#define VVC(name, type, a, ...) \
    vector<vector<type>> name( \
        (a), vector<type>( \
            __VA_ARGS__ \
        ) \
    )
// 3D
#define VVVC(name, type, a, b, ...) \
    vector<vector<vector<type>>> name( \
        (a), vector<vector<type>>( \
            (b), vector<type>( \
                __VA_ARGS__ \
            ) \
        ) \
    )
// 4D
#define VVVVC(name, type, a, b, c, ...) \
    vector<vector<vector<vector<type>>>> name( \
        (a), vector<vector<vector<type>>>( \
            (b), vector<vector<type>>( \
                (c), vector<type>( \
                    __VA_ARGS__ \
                ) \
            ) \
        ) \
    )
// 5D
#define VVVVVC(name, type, a, b, c, d, ...) \
    vector<vector<vector<vector<vector<type>>>>> name( \
        (a), vector<vector<vector<vector<type>>>>( \
            (b), vector<vector<vector<type>>>( \
                (c), vector<vector<type>>( \
                    (d), vector<type>( \
                        __VA_ARGS__ \
                    ) \
                ) \
            ) \
        ) \
    )
// 6D
#define VVVVVVC(name, type, a, b, c, d, e, ...) \
    vector<vector<vector<vector<vector<vector<type>>>>>> name( \
        (a), vector<vector<vector<vector<vector<type>>>>>( \
            (b), vector<vector<vector<vector<type>>>>( \
                (c), vector<vector<vector<type>>>( \
                    (d), vector<vector<type>>( \
                        (e), vector<type>( \
                            __VA_ARGS__ \
                        ) \
                    ) \
                ) \
            ) \
        ) \
    )
template <typename T>
int lwb(const std::vector<T>& vec, const T& x){
    return lower_bound(all(vec), x) - vec.begin();
}
template <typename T>
int upb(const std::vector<T>& vec, const T& x){
    return upper_bound(all(vec), x) - vec.begin();
}
template <typename T>
T max(const std::vector<T>& vec){ return *max_element(all(vec)); }
template <typename T>
T min(const std::vector<T>& vec){ return *min_element(all(vec)); }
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
