#ifndef StaticRMQ_HPP
#define StaticRMQ_HPP

#include <algorithm>
#include <cassert>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

// 更新のない列の最小値と、その最左位置。S の < は狭義弱順序とする。
template<class S, int BlockSize = 64>
class StaticRMQ {
    // 各ブロック内の相対位置は 1 バイト。幅を固定して除算をシフトにする。
    static_assert(8 <= BlockSize && BlockSize <= 256 && (BlockSize & (BlockSize - 1)) == 0,
                  "BlockSize must be a power of two in [8, 256]");
    static constexpr int width = BlockSize;
    // 算術型はブロック全体の最小値も保持し、prod で元配列への間接参照を減らす。
    static constexpr bool cache = std::is_arithmetic_v<S> && !std::is_same_v<S, bool>;
    struct Entry {
        int index;
        std::conditional_t<cache, S, unsigned char> value;
    };
    std::vector<S> a;
    // ブロック先頭からの相対位置。比較で同値なら常に左の要素を選ぶ。
    std::vector<unsigned char> pref, suff;
    std::vector<std::vector<Entry>> rows;

    int pick(int i, int j) const { return a[j] < a[i] ? j : i; }
    Entry entry(int i) const {
        if constexpr (cache) return {i, a[i]};
        else return {i, 0};
    }
    Entry merge(Entry x, Entry y) const {
        if constexpr (cache) return y.value < x.value ? y : x;
        else return a[y.index] < a[x.index] ? y : x;
    }

    template<bool Index>
    auto query(int l, int r) const {
        assert(0 <= l && l < r && r <= size());
        if (r - l <= 8) {
            // 長さ 8 以下なら端から半分ずつに分け、さらに各半分を 2 組の端点で覆う。
            int d = (r - l - 1) / 2, e = d / 2;
            if constexpr (Index) {
                auto half = [&](int i, int j) {
                    return pick(pick(i, i + e), pick(j - e, j));
                };
                return pick(half(l, l + d), half(r - 1 - d, r - 1));
            } else {
                auto half = [&](int i, int j) {
                    return std::min(std::min(a[i], a[i + e]), std::min(a[j - e], a[j]));
                };
                return std::min(half(l, l + d), half(r - 1 - d, r - 1));
            }
        }
        int x = static_cast<unsigned>(l) / width;
        int y = static_cast<unsigned>(r - 1) / width;
        if (x == y) {
            if constexpr (Index)
                return static_cast<int>(std::min_element(a.begin() + l, a.begin() + r) - a.begin());
            else {
                S v = a[l];
                for (int i = l + 1; i < r; ++i) v = std::min(v, a[i]);
                return v;
            }
        }
        int i = x * width + suff[l], j = y * width + pref[r - 1];
        ++x;
        if (x == y) {
            if constexpr (Index) return pick(i, j);
            else return std::min(a[i], a[j]);
        }
        // 両端を除いたブロック区間 [x, y) を重なる二つの区間で覆う。
        int k = std::numeric_limits<unsigned>::digits - 1 - __builtin_clz(y - x);
        const auto& row = rows[k];
        Entry u = row[x], v = row[y - (1 << k)];
        if constexpr (Index) return pick(pick(i, merge(u, v).index), j);
        else return std::min(std::min(a[i], u.value), std::min(v.value, a[j]));
    }

public:
    StaticRMQ() = default;
    explicit StaticRMQ(std::vector<S> v) { build(std::move(v)); }
    int size() const { return static_cast<int>(a.size()); }
    bool empty() const { return a.empty(); }
    void build(std::vector<S> v) {
        assert(v.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
        a = std::move(v);
        rows.clear();
        int n = size();
        pref.resize(n);
        suff.resize(n);
        if (!n) return;
        int m = (n - 1) / width + 1;
        rows.emplace_back(m);
        for (int l = 0; l < n;) {
            int len = std::min(width, n - l), r = l + len - 1;
            Entry p = entry(l), s = entry(r);
            pref[l] = 0;
            suff[r] = static_cast<unsigned char>(len - 1);
            for (int t = 1; t < len; ++t) {
                p = merge(p, entry(l + t));
                s = merge(entry(r - t), s);
                pref[l + t] = static_cast<unsigned char>(p.index - l);
                suff[r - t] = static_cast<unsigned char>(s.index - l);
            }
            rows[0][l / width] = p;
            l += len;
        }
        for (int d = 1; d <= m / 2; d *= 2) {
            int len = m - 2 * d + 1;
            rows.emplace_back(len);
            const auto& prev = rows[rows.size() - 2];
            auto& row = rows.back();
            for (int i = 0; i < len; ++i) row[i] = merge(prev[i], prev[i + d]);
        }
    }
    S get(int i) const { assert(0 <= i && i < size()); return a[i]; }
    int argmin(int l, int r) const { return query<true>(l, r); }
    S prod(int l, int r) const {
        if constexpr (cache) return query<false>(l, r);
        else return a[argmin(l, r)];
    }
    S all_prod() const { return prod(0, size()); }
};

#endif // StaticRMQ_HPP
