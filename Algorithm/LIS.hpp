#ifndef MKREEM_LIS_HPP
#define MKREEM_LIS_HPP

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace lis_detail {

template<class It>
using Item = typename std::iterator_traits<It>::value_type;
template<class R>
using Value = Item<decltype(std::begin(std::declval<const R&>()))>;

template<bool Strict, class T, class Compare>
inline bool before(const T& a, const T& b, Compare& comp) {
    if constexpr (Strict) return comp(a, b);
    else return !comp(b, a);
}

template<class T, class Compare>
constexpr bool ascending = std::is_same_v<Compare, std::less<>> || std::is_same_v<Compare, std::less<T>>;
template<class T, class Compare>
constexpr bool descending = std::is_same_v<Compare, std::greater<>> || std::is_same_v<Compare, std::greater<T>>;
template<class T, class Compare>
constexpr bool fast_integer = std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8 &&
                              (ascending<T, Compare> || descending<T, Compare>);

// 長さ k の最良の末尾を tails[k-1] に保存。返り値が size() なら追加する。
template<bool Strict, class T, class Compare>
inline int position(const std::vector<T>& tails, const T& x, Compare& comp) {
    const int n = int(tails.size());
    auto left = [&](int i) { return before<Strict, T>(tails[i], x, comp); };
    if (!n || left(n - 1)) return n;
    if (n == 1 || left(n - 2)) return n - 1;
    if (!left(0)) return 0;
#ifndef MKREEM_LIS_PORTABLE
    if constexpr (fast_integer<T, Compare>) {
        // 答えは [1,n-2]。左右どちらに進んでも次の探索幅を同じにする。
        int p = 0, width = n - 2;
        while (width > 1) {
            int half = width / 2;
            int mid = p + half;
            p = left(mid) ? mid : p;
            width -= half;
        }
        return p + 1;
    }
#endif
    auto it = tails.begin() + 1;
    if constexpr (Strict) it = std::lower_bound(it, tails.end() - 2, x, comp);
    else it = std::upper_bound(it, tails.end() - 2, x, comp);
    return int(it - tails.begin());
}

template<bool Strict, class T, class Compare>
inline int push(std::vector<T>& tails, const T& x, Compare& comp) {
    int p = position<Strict>(tails, x, comp);
    if (p == int(tails.size())) tails.push_back(x);
    else tails[p] = x;
    return p + 1;
}

#ifndef MKREEM_LIS_PORTABLE
// 連続した比較はまとめて実行し、自動ベクトル化を可能にする。
template<bool Strict, class It, class Compare>
int monotone_length(It first, int n, Compare& comp) {
    using T = Item<It>;
    bool increasing = before<Strict, T>(first[0], first[1], comp);
    int i = 1;
    for (; n - i >= 64; i += 64) {
        unsigned diff = 0;
        for (int j = 0; j < 64; ++j)
            diff |= unsigned(before<Strict, T>(first[i+j-1], first[i+j], comp) != increasing);
        if (diff) return 0;
    }
    for (; i < n; ++i)
        if (before<Strict, T>(first[i-1], first[i], comp) != increasing) return 0;
    return increasing ? n : 1;
}

// 狭義のとき末尾値は相異なる。値域が 64 に収まれば 1 ワードで管理できる。
// 符号付き型の両端を引く可能性があるので、差は符号なしで求める。
template<bool Asc, class It>
int small_domain(It first, It last) {
    using T = Item<It>;
    using U = std::make_unsigned_t<T>;
    T lo = *first, hi = lo;
    for (int i = 1; i < 64; ++i) {
        T x = first[i];
        lo = std::min(lo, x);
        hi = std::max(hi, x);
    }
    if (U(U(hi) - U(lo)) >= 64 || lo == hi) return -1;
    // 64 個の連続値が型の範囲内に収まる起点を選ぶ。端で差が折り返して
    // 正反対の端の値まで小さいオフセットと判定されるのを防ぐ。
    if constexpr (Asc) lo = std::min(lo, T(std::numeric_limits<T>::max() - 63));
    else hi = std::max(hi, T(std::numeric_limits<T>::lowest() + 63));
    std::uint64_t mask = 0;
    for (; first != last; ++first) {
        U d = Asc ? U(U(*first) - U(lo)) : U(U(hi) - U(*first));
        if (d >= 64) return -1;
        const std::uint64_t b = std::uint64_t(1) << d;
        const std::uint64_t ge = mask & -b;
        mask = (mask ^ (ge & -ge)) | b;
    }
    int count = 0;
    for (; mask; mask &= mask - 1) ++count;
    return count;
}
#endif

struct LengthOnly {};
#ifndef MKREEM_LIS_PORTABLE

// 同じ tails に対する複数の二分探索を並列に進める。
// 先行する更新は各末尾を小さくするだけなので、探索位置は右へしか動かない。
// 1 更新で移動するのは高々 1。入力順に補正すれば逐次版と同じになる。
template<bool Strict, int B, class It, class Compare, class Emit>
inline void batch(std::vector<Item<It>>& tails, It first, Compare& comp, Emit& emit) {
    using T = Item<It>;
    const int n = int(tails.size());
    int pos[B] = {};
    T x[B];
    for (int j = 0; j < B; ++j) x[j] = first[j];
    const T* t = tails.data();
    for (int width = n; width > 1;) {
        int h = width / 2;
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 8
#endif
        for (int j = 0; j < B; ++j) {
            int m = pos[j] + h;
            pos[j] = before<Strict>(t[m-1], x[j], comp) ? m : pos[j];
        }
        width -= h;
    }
    for (int j = 0; j < B; ++j) {
        int p = pos[j];
        while (p < int(tails.size()) && before<Strict>(tails[p], x[j], comp)) ++p;
        if (p == int(tails.size())) tails.push_back(x[j]);
        else tails[p] = x[j];
        if constexpr (!std::is_same_v<Emit, LengthOnly>) emit(p + 1);
    }
}
#endif

template<bool Strict, class It, class Compare, class Emit>
int scan(It first, It last, Compare& comp, Emit emit) {
    using T = Item<It>;
    std::vector<T> tails;
    if constexpr (std::is_base_of_v<std::random_access_iterator_tag,
                                    typename std::iterator_traits<It>::iterator_category>) {
        if (first == last) return 0;
        assert(last - first >= 0 && last - first <= std::numeric_limits<int>::max());
        int n = int(last - first);
#ifndef MKREEM_LIS_PORTABLE
        if constexpr (std::is_same_v<Emit, LengthOnly> && fast_integer<T, Compare>) {
            if (n >= 64) {
                if constexpr (Strict) {
                    int len = small_domain<ascending<T, Compare>>(first, last);
                    if (len >= 0) return len;
                }
                if (int len = monotone_length<Strict>(first, n, comp)) return len;
            }
        }
#endif
        tails.reserve(std::min(n, 512));
#ifndef MKREEM_LIS_PORTABLE
        if constexpr (fast_integer<T, Compare>) {
            constexpr int block = 8;
            while (last - first >= block) {
                const int k = int(tails.size());
                T x = *first;
                if constexpr (Strict) {
                    if (first[1] == x) {
                        int len = push<Strict>(tails, x, comp);
                        do {
                            if constexpr (!std::is_same_v<Emit, LengthOnly>) emit(len);
                            else (void)len;
                            ++first;
                        } while (first != last && *first == x);
                        continue;
                    }
                }
                if (k >= 8 && before<Strict>(tails[0], x, comp) && !before<Strict>(tails[k-2], x, comp)) {
                    batch<Strict, block>(tails, first, comp, emit);
                    first += block;
                } else {
                    int len = push<Strict>(tails, x, comp);
                    if constexpr (!std::is_same_v<Emit, LengthOnly>) emit(len);
                    else (void)len;
                    ++first;
                }
            }
        }
#endif
    }
    for (; first != last; ++first) {
        int len = push<Strict, T>(tails, *first, comp);
        if constexpr (!std::is_same_v<Emit, LengthOnly>) emit(len);
        else (void)len;
    }
    return int(tails.size());
}

template<class R>
int size_of(const R& a) {
    assert(std::size(a) <= std::size_t(std::numeric_limits<int>::max()));
    return int(std::size(a));
}

inline int maximum(const std::vector<int>& d) {
    return d.empty() ? 0 : *std::max_element(d.begin(), d.end());
}

template<class R>
std::vector<Value<R>> gather(const R& a, const std::vector<int>& indices) {
    std::vector<Value<R>> values;
    values.reserve(indices.size());
    for (int i : indices) values.push_back(a[i]);
    return values;
}

} // namespace lis_detail

template<bool Strict = true, class It, class Compare = std::less<>, class = lis_detail::Item<It>>
int lis_length(It first, It last, Compare comp = {}) {
    return lis_detail::scan<Strict>(first, last, comp, lis_detail::LengthOnly{});
}

template<bool Strict = true, class R, class Compare = std::less<>, class = lis_detail::Value<R>>
int lis_length(const R& a, Compare comp = {}) {
    return lis_length<Strict>(std::begin(a), std::end(a), comp);
}

// 旧 API。LIS<int, false>(a) も従来通り使える。
template<typename T, bool strict = true>
int LIS(const std::vector<T>& a) {
    return lis_length<strict>(a);
}

namespace lis_detail {

template<bool Strict, class It, class Compare>
std::vector<int> levels(It first, It last, Compare& comp, int& length) {
    std::vector<int> d;
    if constexpr (std::is_base_of_v<std::random_access_iterator_tag,
                                    typename std::iterator_traits<It>::iterator_category>) {
        if (first != last) d.reserve(last - first);
    }
    length = scan<Strict>(first, last, comp, [&](int k) { d.push_back(k); });
    return d;
}

} // namespace lis_detail

template<bool Strict = true, class It, class Compare = std::less<>, class = lis_detail::Item<It>>
std::vector<int> lis_ending_lengths(It first, It last, Compare comp = {}) {
    int length;
    return lis_detail::levels<Strict>(first, last, comp, length);
}

template<bool Strict = true, class R, class Compare = std::less<>, class = lis_detail::Value<R>>
std::vector<int> lis_ending_lengths(const R& a, Compare comp = {}) {
    return lis_ending_lengths<Strict>(std::begin(a), std::end(a), comp);
}

template<bool Strict = true, class It, class Compare = std::less<>, class = lis_detail::Item<It>>
std::vector<int> lis_starting_lengths(It first, It last, Compare comp = {}) {
    using T = lis_detail::Item<It>;
    auto b = std::make_reverse_iterator(last), e = std::make_reverse_iterator(first);
    std::vector<int> d;
    if constexpr (lis_detail::fast_integer<T, Compare> && lis_detail::ascending<T, Compare>)
        d = lis_ending_lengths<Strict>(b, e, std::greater<>());
    else if constexpr (lis_detail::fast_integer<T, Compare> && lis_detail::descending<T, Compare>)
        d = lis_ending_lengths<Strict>(b, e, std::less<>());
    else
        d = lis_ending_lengths<Strict>(b, e, [&](const auto& x, const auto& y) { return comp(y, x); });
    std::reverse(d.begin(), d.end());
    return d;
}

template<bool Strict = true, class R, class Compare = std::less<>, class = lis_detail::Value<R>>
std::vector<int> lis_starting_lengths(const R& a, Compare comp = {}) {
    return lis_starting_lengths<Strict>(std::begin(a), std::end(a), comp);
}

// 同じ段の値は出現順に非増加。直前の段で一番右の添字が必ず使える。
template<bool Strict = true, class It, class Compare = std::less<>, class = lis_detail::Item<It>>
std::vector<int> lis_indices(It first, It last, Compare comp = {}) {
    int k;
    auto d = lis_detail::levels<Strict>(first, last, comp, k);
    std::vector<int> result(k);
    for (int i = int(d.size()); k > 0;) {
        --i;
        if (d[i] == k) result[--k] = i;
    }
    return result;
}

template<bool Strict = true, class R, class Compare = std::less<>, class = lis_detail::Value<R>>
std::vector<int> lis_indices(const R& a, Compare comp = {}) {
    return lis_indices<Strict>(std::begin(a), std::end(a), comp);
}

template<bool Strict = true, class It, class Compare = std::less<>, class = lis_detail::Item<It>>
auto lis_values(It first, It last, Compare comp = {}) {
    static_assert(std::is_base_of_v<std::forward_iterator_tag, typename std::iterator_traits<It>::iterator_category>,
                  "lis_values requires a forward iterator");
    auto idx = lis_indices<Strict>(first, last, comp);
    std::vector<lis_detail::Item<It>> values;
    values.reserve(idx.size());
    int prev = 0;
    for (int i : idx) {
        std::advance(first, i - prev);
        values.push_back(*first);
        prev = i;
    }
    return values;
}

template<bool Strict = true, class R, class Compare = std::less<>, class = lis_detail::Value<R>>
auto lis_values(const R& a, Compare comp = {}) {
    return lis_values<Strict>(std::begin(a), std::end(a), comp);
}

struct LisMembership {
    std::vector<bool> possible, essential;
};

namespace lis_detail {

// 逆向きに各段で接続可能な最大値を保持。残りの判定は O(N)。
// 各段の最初の候補を必須と仮定し、2 個目が見つかった時点で取り消す。
template<bool Strict, bool Possible, bool Essential, class R, class Compare>
LisMembership membership(const R& a, Compare& comp) {
    int length;
    auto d = levels<Strict>(std::begin(a), std::end(a), comp, length);
    int n = int(d.size());
    LisMembership result;
    if constexpr (Possible) result.possible.resize(n);
    if constexpr (Essential) result.essential.resize(n);
    std::vector<int> best(length, -1);
    for (int i = n; i-- > 0;) {
        int k = d[i] - 1;
        if (k + 1 != length &&
            (best[k+1] < 0 || !before<Strict, Value<R>>(a[i], a[best[k+1]], comp))) continue;
        if constexpr (Possible) result.possible[i] = true;
        if constexpr (Essential) {
            if (best[k] == -1) result.essential[i] = true;
            else result.essential[best[k]] = false;
        }
        best[k] = i;
    }
    return result;
}

} // namespace lis_detail

template<bool Strict = true, class R, class Compare = std::less<>>
LisMembership lis_membership(const R& a, Compare comp = {}) {
    return lis_detail::membership<Strict, true, true>(a, comp);
}

template<bool Strict = true, class R, class Compare = std::less<>>
std::vector<bool> lis_possible(const R& a, Compare comp = {}) {
    return lis_detail::membership<Strict, true, false>(a, comp).possible;
}

template<bool Strict = true, class R, class Compare = std::less<>>
std::vector<bool> lis_essential(const R& a, Compare comp = {}) {
    return lis_detail::membership<Strict, false, true>(a, comp).essential;
}

// 右端から復元すると各段で添字は最大、値は最小となる。
// 等価な値の選び方が複数あるときは、左から詰めて添字も最小にする。
template<bool Strict = true, class R, class Compare = std::less<>>
std::vector<int> lis_lexicographic_indices(const R& a, Compare comp = {}) {
    auto idx = lis_indices<Strict>(a, comp);
    int i = 0;
    for (int& j : idx) {
        while (comp(a[i], a[j]) || comp(a[j], a[i])) ++i;
        j = i++;
    }
    return idx;
}

template<bool Strict = true, class R, class Compare = std::less<>>
auto lis_lexicographic_values(const R& a, Compare comp = {}) {
    return lis_detail::gather(a, lis_lexicographic_indices<Strict>(a, comp));
}

// 値よりも添字列を優先して辞書順最小にする。
template<bool Strict = true, class R, class Compare = std::less<>>
std::vector<int> lis_earliest_indices(const R& a, Compare comp = {}) {
    auto d = lis_starting_lengths<Strict>(a, comp);
    int k = lis_detail::maximum(d);
    std::vector<int> idx;
    idx.reserve(k);
    for (int i = 0; k > 0; ++i) {
        if (d[i] == k) {
            idx.push_back(i);
            --k;
        }
    }
    return idx;
}

namespace lis_detail {

// 値の小さい順に処理し、添字に関する prefix を Fenwick 木で集約する。
// 狭義では同値を添字の降順に処理することで、それらを互いに接続させない。
template<bool Strict, class State, class R, class Compare, class Merge, class Extend>
State prefix_dp(const R& a, Compare& comp, Merge merge, Extend extend) {
    const int n = size_of(a);
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int i, int j) {
        if (comp(a[i], a[j])) return true;
        if (comp(a[j], a[i])) return false;
        return Strict ? i > j : i < j;
    });
    std::vector<State> tree(n);
    auto prefix = [&](int k) {
        State s{};
        for (; k; k &= k - 1) merge(s, tree[k-1]);
        return s;
    };
    for (int i : order) {
        State next = extend(prefix(i), i);
        for (unsigned k = unsigned(i) + 1; k <= unsigned(n); k += k & -k)
            merge(tree[k-1], next);
    }
    return prefix(n);
}

} // namespace lis_detail

// 添字が異なれば別の部分列。空列には空部分列が 1 個ある。
// 組み込み整数の桁あふれは最終結果に影響するときだけ報告する。
template<bool Strict = true, class Count = std::uint64_t, class R, class Compare = std::less<>>
Count lis_count(const R& a, Compare comp = {}) {
    struct State {
        int length = 0;
        Count ways = Count(0);
        bool overflow = false;
    };
    auto merge = [](State& s, const State& t) {
        if (s.length < t.length) s = t;
        else if (s.length == t.length && s.length) {
            if constexpr (std::numeric_limits<Count>::is_integer && std::numeric_limits<Count>::is_bounded) {
                if (s.overflow || t.overflow || std::numeric_limits<Count>::max() - s.ways < t.ways) {
                    s.overflow = true;
                    return;
                }
            }
            s.ways += t.ways;
        }
    };
    auto ans = lis_detail::prefix_dp<Strict, State>(a, comp, merge, [](State s, int) {
        if (s.length == 0) s.ways = Count(1);
        ++s.length;
        return s;
    });
    if (ans.overflow) throw std::overflow_error("lis_count overflow");
    return ans.length ? ans.ways : Count(1);
}

template<class Weight>
struct WeightedLISResult {
    Weight weight;
    std::vector<int> indices;
};

// 空部分列を許す最大重み。負の重みしかなければ重み 0。
template<bool Strict = true, class R, class W, class Compare = std::less<>>
auto weighted_lis(const R& a, const W& weights, Compare comp = {}) {
    using U = lis_detail::Value<W>;
    using Weight = std::conditional_t<std::is_integral_v<U> && (sizeof(U) < sizeof(long long)), long long, U>;
    struct State {
        Weight weight{};
        int last = -1;
    };
    int n = lis_detail::size_of(a);
    if (std::size(a) != std::size(weights)) throw std::invalid_argument("weighted_lis: unequal sizes");
    std::vector<int> prev(n, -1);
    auto ans = lis_detail::prefix_dp<Strict, State>(a, comp, [](State& s, const State& t) {
        if (s.weight < t.weight) s = t;
    }, [&](State s, int i) {
        Weight w = weights[i];
        if constexpr (std::numeric_limits<Weight>::is_integer && std::numeric_limits<Weight>::is_bounded) {
            if (w > 0 && s.weight > std::numeric_limits<Weight>::max() - w)
                throw std::overflow_error("weighted_lis overflow");
        }
        prev[i] = s.last;
        return State{s.weight + w, i};
    });
    std::vector<int> idx;
    for (int i = ans.last; i >= 0; i = prev[i]) idx.push_back(i);
    std::reverse(idx.begin(), idx.end());
    return WeightedLISResult<Weight>{ans.weight, std::move(idx)};
}

namespace lis_detail {

// 山の左右どちらかが頂点だけの場合も許す。
template<bool Strict, bool Restore, class R, class Compare>
auto bitonic(const R& a, Compare comp) {
    int n = size_of(a);
    auto l = lis_ending_lengths<Strict>(a, comp);
    auto r = lis_ending_lengths<Strict>(std::rbegin(a), std::rend(a), comp);
    int length = 0, peak = 0;
    for (int i = 0; i < n; ++i) {
        int len = l[i] - 1 + r[n-1-i];
        if (len > length) {
            peak = i;
            length = len;
        }
    }
    if constexpr (!Restore) return length;
    else {
        std::vector<int> idx(length);
        if (n == 0) return idx;
        int p = l[peak];
        for (int i = peak; p > 0; --i) {
            if (l[i] == p) idx[--p] = i;
        }
        p = l[peak];
        for (int i = peak + 1; p < length; ++i) {
            if (r[n-1-i] == length - p) idx[p++] = i;
        }
        return idx;
    }
}

} // namespace lis_detail

template<bool Strict = true, class R, class Compare = std::less<>>
int bitonic_length(const R& a, Compare comp = {}) {
    return lis_detail::bitonic<Strict, false>(a, comp);
}

template<bool Strict = true, class R, class Compare = std::less<>>
std::vector<int> bitonic_indices(const R& a, Compare comp = {}) {
    return lis_detail::bitonic<Strict, true>(a, comp);
}

// 増加部分列への最小分割。現在の末尾が接続可能な最大値である列を選ぶ。
template<bool Strict = true, class R, class Compare = std::less<>>
std::vector<std::vector<int>> lis_partition(const R& a, Compare comp = {}) {
    std::vector<std::vector<int>> groups;
    int n = lis_detail::size_of(a);
    for (int i = 0; i < n; ++i) {
        auto it = std::partition_point(groups.begin(), groups.end(), [&](const auto& g) {
            return !lis_detail::before<Strict, lis_detail::Value<R>>(a[g.back()], a[i], comp);
        });
        if (it == groups.end()) groups.push_back({i});
        else it->push_back(i);
    }
    return groups;
}

// 点集合の鎖。入力順は問わない。同一 x を使えない場合は y の逆順に並べる。
namespace lis_detail {
template<bool StrictX, bool StrictY, bool Restore, class R, class CompareX, class CompareY>
auto chain(const R& points, CompareX cx, CompareY cy) {
    int n = lis_detail::size_of(points);
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int i, int j) {
        const auto& a = points[i];
        const auto& b = points[j];
        if (cx(a.first, b.first)) return true;
        if (cx(b.first, a.first)) return false;
        if (cy(a.second, b.second)) return !StrictX;
        if (cy(b.second, a.second)) return StrictX;
        return i < j;
    });
    if constexpr (StrictX && !StrictY) {
        // y の同値が許されても同一点を 2 回以上選ばない。
        order.erase(std::unique(order.begin(), order.end(), [&](int i, int j) {
            const auto& a = points[i];
            const auto& b = points[j];
            return !cx(a.first, b.first) && !cx(b.first, a.first) &&
                   !cy(a.second, b.second) && !cy(b.second, a.second);
        }), order.end());
    }
    auto by_y = [&](int i, int j) { return cy(points[i].second, points[j].second); };
    if constexpr (!Restore) return lis_length<StrictY>(order, by_y);
    else {
        auto idx = lis_indices<StrictY>(order, by_y);
        for (int& i : idx) i = order[i];
        return idx;
    }
}
} // namespace lis_detail

template<bool StrictX = true, bool StrictY = true, class R,
         class CompareX = std::less<>, class CompareY = std::less<>>
std::vector<int> lis_2d_indices(const R& points, CompareX cx = {}, CompareY cy = {}) {
    return lis_detail::chain<StrictX, StrictY, true>(points, cx, cy);
}

template<bool StrictX = true, bool StrictY = true, class R,
         class CompareX = std::less<>, class CompareY = std::less<>>
int lis_2d_length(const R& points, CompareX cx = {}, CompareY cy = {}) {
    return lis_detail::chain<StrictX, StrictY, false>(points, cx, cy);
}

#endif // MKREEM_LIS_HPP
