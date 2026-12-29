#ifndef OfflineDynamicForestSum_HPP
#define OfflineDynamicForestSum_HPP

#include <algorithm>
#include <array>
#include <type_traits>
#include <cassert>
#include <cstddef>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

// 問い合わせ番号を時刻に用い、両端点の変化を時間分割で処理する。
template<class T>
class OfflineDynamicForestSum {
    // stamp は追加なら時刻、削除なら時刻のビット反転。時刻は直前までの照会数。
    struct Change { int u, v, stamp; };
    struct Add { int t, v; T value; };
    struct Edge { int u, v, other; };
    struct Offset { int start, end, add; };
    std::vector<T> init;
    std::vector<int> asks;
    std::vector<Change> changes;
    std::vector<Add> adds;

    void check([[maybe_unused]] int x) const { assert(0 <= x && x < int(init.size())); }
    void record(int u, int v, int stamp) {
        check(u); check(v);
        assert(u != v);
        if (u > v) std::swap(u, v);
        changes.push_back({u, v, stamp});
    }
    static int root(int* p, int x) {
        // 親が根なら、経路短縮の書き込みは不要。
        x = p[x];
        while (x != p[x]) {
            p[x] = p[p[x]];
            x = p[x];
        }
        return x;
    }
    static void join(int* p, int x, int y) {
        x = root(p, x); y = root(p, y);
        assert(x != y);
        p[std::max(x, y)] = std::min(x, y);
    }
    // 親の番号は常に小さい。昇順に走査すれば一度で縮約と集計ができる。
    static void fold(int* p, const std::vector<T>& src, std::vector<T>& dst) {
        dst.clear();
        for (int i = 0; i < int(src.size()); ++i) {
            if (p[i] == i) {
                p[i] = int(dst.size());
                dst.push_back(src[i]);
            } else {
                p[i] = p[p[i]];
                dst[p[i]] += src[i];
            }
        }
    }
    // どの時刻まで接続が続くかで、辺の付け替えが可能な範囲を判断する。
    template<class U>
    std::vector<T> scheduled() const {
        struct Node {
            U sum;
            int p, expire, count;
        };
        int n = int(init.size()), m = int(changes.size());
        std::vector<Node> a;
        // index は link なら対応する cut、cut なら対応する link（連結後はその期限を持つ子）。
        // 最後まで残る辺は期限 m とする。
        std::vector<int> index(changes.size() + 1, m);
        long long budget = 48LL * (init.size() + changes.size() + adds.size() + asks.size());
        {
            // 未対応の link は次の位置をビット反転して持つ。未削除の辺は最後にまとめて m に戻す。
            std::vector<int> first(n, ~m);
            for (int i = 0; i < m; ++i) {
                const auto& e = changes[i];
#if defined(__GNUC__) || defined(__clang__)
                if (i < m - 24) __builtin_prefetch(&first[changes[i+24].u]);
#endif
                if (e.stamp >= 0) {
                    index[i] = first[e.u];
                    first[e.u] = ~i;
                } else {
                    int* p = &first[e.u];
                    for (;;) {
                        assert(*p != ~m);
                        if (changes[~*p].v == e.v) break;
                        p = &index[~*p];
                        if (--budget < 0) return {};
                    }
                    int j = ~*p;
                    *p = index[j];
                    index[j] = i;
                    index[i] = j;
                }
            }
        }

        for (int& x : index) if (x < 0) x = m;
        // どの期限で足切りしても同じ連結成分になる森を保つ。
        // 期限 t 以上の辺でつながる頂点は、新しい辺の端点として交換可能。
        auto insert = [&](int x, int y, int t) {
            while (a[x].expire >= t && a[y].expire >= t) {
                x = a[x].p;
                y = a[y].p;
                budget -= 2;
            }
            while (a[x].expire >= t) { x = a[x].p; --budget; }
            while (a[y].expire >= t) { y = a[y].p; --budget; }
            struct Delta {
                U sum = 0;
                int count = 0;
            };
            Delta dx, dy;
            auto ascend = [&](int& v, Delta d) {
                --budget;
                a[v].sum += d.sum;
                a[v].count += d.count;
                v = a[v].p;
            };
            for (;;) {
                if (a[x].count + dx.count > a[y].count + dy.count) {
                    std::swap(x, y);
                    std::swap(dx, dy);
                }
                --budget;
                int parent = a[x].p, when = a[x].expire;
                a[x].p = y;
                a[x].expire = t;
                index[t] = x;
                // x の元の親辺は y と parent を結ぶ辺に移せる。
                // dx, dy はそれぞれ元の祖先へまだ反映していない差分。
                Delta lost{U(U(0) - a[x].sum), -a[x].count};
                a[x].sum += dx.sum;
                a[x].count += dx.count;
                dy.sum += a[x].sum;
                dy.count += a[x].count;
                if (parent < 0) {
                    while (y >= 0) ascend(y, dy);
                    return;
                }
                dx = lost;
                x = parent;
                t = when;
                while (a[x].expire >= t) ascend(x, dx);
                while (a[y].expire >= t) ascend(y, dy);
            }
        };
        // 最も期限の近い辺を外すと、実際に cut された後の成分と一致する。
        auto split = [&](int i) {
            int v = index[i], x = a[v].p;
            a[v].p = a[v].expire = -1;
            U sum = a[v].sum;
            int count = a[v].count;
            while (x >= 0) {
                --budget;
                a[x].sum -= sum;
                a[x].count -= count;
                x = a[x].p;
            }
        };
        a.reserve(n);
        for (T val : init) a.push_back({U(val), -1, -1, 1});
        int i = 0, j = 0;
        // 初めからある辺を終了時刻の降順に連結する。
        {
            auto connect = [&](int x, int y, int end) {
                while (a[x].p >= 0) x = a[x].p;
                while (a[y].p >= 0) y = a[y].p;
                if (a[x].count > a[y].count) std::swap(x, y);
                a[x].p = y;
                a[x].expire = end;
                index[end] = x;
                a[y].sum += a[x].sum;
                a[y].count += a[x].count;
            };
            while (i < m && changes[i].stamp == 0) {
#if defined(__GNUC__) || defined(__clang__)
                if (i < m - 20) {
                    const auto& f = changes[i+20];
                    __builtin_prefetch(&a[f.u]);
                    __builtin_prefetch(&a[f.v]);
                }
#endif
                auto c = changes[i];
                if (index[i] == m) connect(c.u, c.v, m);
                ++i;
            }
            // 位置 z >= i の link は期限が z より後。相手が i 未満なら初期辺の cut。
            for (int z = m; z-- > i; ) {
#if defined(__GNUC__) || defined(__clang__)
                if (z >= 16) {
                    auto f = changes[z-16];
                    __builtin_prefetch(&a[f.u]);
                    __builtin_prefetch(&a[f.v]);
                }
#endif
                if (index[z] >= i) continue;
                auto c = changes[z];
                connect(c.u, c.v, z);
            }
        }
        std::vector<T> out;
        out.reserve(asks.size());
        for (int time = 0; time < int(asks.size()); ++time) {
            if (budget < 0) return {};
#if defined(__GNUC__) || defined(__clang__)
            if (time < int(asks.size()) - 12) __builtin_prefetch(&a[asks[time+12]]);
            if (j < int(adds.size()) - 5) __builtin_prefetch(&a[adds[j+5].v]);
#endif
            while (i < m) {
                auto e = changes[i];
                if ((e.stamp >= 0 ? e.stamp : ~e.stamp) != time) break;
                if (budget < 0) return {};
#if defined(__GNUC__) || defined(__clang__)
                if (i < m - 10 && index[i+10] < n)
                    __builtin_prefetch(&a[index[i+10]]);
                if (i < m - 24) {
                    auto f = changes[i+24];
                    __builtin_prefetch(&a[f.u]);
                    __builtin_prefetch(&a[f.v]);
                }
#endif
                if (e.stamp >= 0) {
                    insert(e.u, e.v, index[i]);
                } else {
                    split(i);
                }
                ++i;
            }
            while (j < int(adds.size()) && adds[j].t == time) {
                if (budget < 0) return {};
                auto c = adds[j++];
                for (int v = c.v; v >= 0; v = a[v].p) {
                    --budget;
                    a[v].sum += U(c.value);
                }
            }
            int v = asks[time];
            while (a[v].p >= 0) { --budget; v = a[v].p; }
            // 符号付きでも内部の減算は符号なしで行い、最後に値を戻す。
            U sum = a[v].sum;
            if constexpr (std::is_signed_v<T>) {
                if (sum > U(std::numeric_limits<T>::max())) {
                    out.push_back(T(-1 - T(U(~sum))));
                    continue;
                }
            }
            out.push_back(T(sum));
        }
        return out;
    }
public:
    explicit OfflineDynamicForestSum(std::vector<T> values)
        : init(std::move(values)) {}
    void reserve(int q) {
        assert(q >= 0);
        changes.reserve(init.size() + 2 * std::size_t(q));
        adds.reserve(q);
        asks.reserve(q);
    }
    void link(int u, int v) { record(u, v, int(asks.size())); }
    void cut(int u, int v) { record(u, v, ~int(asks.size())); }
    void add(int v, const T& x) {
        check(v);
        adds.push_back({int(asks.size()), v, x});
    }
    int query_sum(int v) {
        check(v);
        asks.push_back(v);
        return int(asks.size()) - 1;
    }
    int query_subtree_sum(int p, int v) {
        cut(p, v);
        int id = query_sum(v);
        link(p, v);
        return id;
    }

    std::vector<T> solve() const {
        int n = int(init.size()), k = int(asks.size());
        if (!k) return {};
        if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
            // 操作の偏りで探索が長くなる場合は、元の時間分割で解き直す。
            auto result = scheduled<std::make_unsigned_t<T>>();
            if (!result.empty()) return result;
        }
        // 小さい端点ごとに逆順に走査し、同一辺の追加と削除を対応付ける。
        std::vector<int> waiting(n, -1), mate(changes.size(), k);
        std::vector<int> head(n, -1), prev(changes.size());
        for (int i = 0; i < int(changes.size()); ++i) {
            int& top = head[changes[i].u];
            prev[i] = top;
            top = i;
        }
        for (int first : head) {
            for (int i = first; i != -1; i = prev[i]) {
                const auto& e = changes[i];
                int& j = waiting[e.v];
                if (e.stamp < 0) {
                    assert(j == -1);
                    j = i;
                } else if (j != -1) {
                    mate[i] = ~changes[j].stamp;
                    mate[j] = e.stamp;
                    j = -1;
                }
            }
        }
        std::vector<int> left(n), right(n), ask = asks, point;
        std::vector<Edge> starts, ends;
        std::vector<Offset> at(std::size_t(k) + 1);
        starts.reserve(changes.size() / 2);
        ends.reserve(changes.size() / 2);
        point.reserve(adds.size());
        std::iota(left.begin(), left.end(), 0);
        int i = 0, j = 0;
        for (int t = 0; t <= k; ++t) {
            at[t] = {int(starts.size()), int(ends.size()), j};
            if (t == k) break;
            while (i < int(changes.size())) {
                const auto& e = changes[i];
                bool insertion = e.stamp >= 0;
                if ((insertion ? e.stamp : ~e.stamp) != t) break;
                int other = mate[i++];
                if (other == t) continue;
                if (!insertion) ends.push_back({e.u, e.v, other});
                else if (t) starts.push_back({e.u, e.v, other});
                else if (other == k) join(left.data(), e.u, e.v);
            }
            while (j < int(adds.size()) && adds[j].t == t) point.push_back(adds[j++].v);
        }
        auto prefix = [&](int t) {
            return t + 2LL * at[t].start + 2LL * at[t].end + at[t].add;
        };
        std::vector<int> id;
        std::vector<T> packed;
        auto remap = [&](int l, int r, int* p, std::vector<T>& a) {
            if (r - l == 1) { ask[l] = p[ask[l]]; return; }
            auto visit = [&](auto rename) {
                auto b = at[l + 1], e = at[r];
                for (int x = l; x < r; ++x) rename(ask[x]);
                for (int x = b.add; x < e.add; ++x) rename(point[x]);
                for (int x = b.start; x < e.start; ++x) { rename(starts[x].u); rename(starts[x].v); }
                for (int x = b.end; x < e.end; ++x) { rename(ends[x].u); rename(ends[x].v); }
            };
            // 孤立点が多い森では、子で参照される成分だけを残す。
            if (int(a.size()) <= prefix(r) - prefix(l + 1) + 1) {
                visit([&](int& x) { x = p[x]; });
            } else {
                id.assign(a.size(), -1);
                packed.clear();
                visit([&](int& x) {
                    int w = p[x];
                    if (id[w] < 0) { id[w] = int(packed.size()); packed.push_back(a[w]); }
                    x = id[w];
                });
                a.assign(packed.begin(), packed.end());
            }
        };
        std::vector<T> a, out(k);
        fold(left.data(), init, a);
        for (int x = 0; x < at[1].add; ++x) a[left[point[x]]] += adds[x].value;
        remap(0, k, left.data(), a);
        // 子に残す内部時刻の重みは親の 3/4 以下。深さごとに左右の領域を使い回す。
        std::array<std::vector<T>, 6 * (std::numeric_limits<int>::digits + 4)> buf;
        auto dfs = [&](auto&& self, int l, int r, const std::vector<T>& s, int d) -> void {
            if (r - l == 1) { out[l] = s[ask[l]]; return; }
            int m = l + (r - l) / 2;
            // 特定の時刻に大量の辺イベントが集中しても、子に持ち越す量を制限する。
            auto begin = prefix(l+1), end = prefix(r);
            if (std::max(prefix(m)-begin, end-prefix(m+1)) > 3*(end-begin)/4) {
                int lo = l+1, hi = r-1;
                while (lo < hi) {
                    int mid = lo + (hi-lo)/2;
                    if (prefix(mid+1) < (begin+end)/2) lo = mid+1;
                    else hi = mid;
                }
                m = lo;
            }
            auto& x = buf[d];
            auto& y = buf[d + 1];
            std::iota(left.begin(), left.begin() + s.size(), 0);
            std::iota(right.begin(), right.begin() + s.size(), 0);
            // 各子区間で常に存在する辺を縮約。時刻 m の変更はここで使い切る。
            for (int z = at[m].end; z < at[r].end; ++z) {
                auto e = ends[z];
                if (e.other <= l) join(left.data(), e.u, e.v);
            }
            for (int z = at[l + 1].start; z < at[m + 1].start; ++z) {
                auto e = starts[z];
                if (e.other >= r) join(right.data(), e.u, e.v);
            }
            fold(left.data(), s, x);
            fold(right.data(), s, y);
            for (int z = at[l + 1].add; z < at[m + 1].add; ++z) y[right[point[z]]] += adds[z].value;
            remap(l, m, left.data(), x);
            remap(m, r, right.data(), y);
            self(self, l, m, x, d + 2);
            self(self, m, r, y, d + 2);
        };
        dfs(dfs, 0, k, a, 0);
        return out;
    }
};
#endif // OfflineDynamicForestSum_HPP
