#ifndef MKREEM_OFFLINE_DYNAMIC_CONNECTIVITY_HPP
#define MKREEM_OFFLINE_DYNAMIC_CONNECTIVITY_HPP

#include "../DataStructure/RollbackUnionFind.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

// 無向多重グラフ。時刻は問い合わせでのみ進め、並行して存在する同じ辺をまとめる。
// 連結成分和を使う場合は頂点値・全ての中間和および回答を Sum で表せること。
template <class Sum = long long>
class OfflineDynamicConnectivity {
    using Key = std::uint64_t;
    struct Hash {
        std::size_t operator()(Key x) const {
            x ^= x >> 30;
            x *= 0xbf58476d1ce4e5b9ULL;
            x ^= x >> 27;
            x *= 0x94d049bb133111ebULL;
            return static_cast<std::size_t>(x ^ (x >> 31));
        }
    };
    struct Active { int begin, count; };
    struct Edge { int u, v; }; // v < 0 は頂点加算、~v は加算値の番号
    struct Interval { int l, r; Edge edge; };
    struct Query { int u, v; }; // v = -1 ならサイズ、-2 なら成分和、u = -1 なら成分数
    int n_;
    bool need_sums_ = false;
    std::unordered_map<Key, Active, Hash> active_;
    std::vector<Interval> intervals_;
    std::vector<Query> queries_;
    std::vector<Sum> initial_, values_;

    static int checked_size(std::size_t n) {
        if (n > std::size_t(std::numeric_limits<int>::max()))
            throw std::length_error("OfflineDynamicConnectivity: too many entries");
        return static_cast<int>(n);
    }
    void check(int v) const { assert(0 <= v && v < n_); (void)v; }
    Key key(int u, int v) const {
        check(u);
        check(v);
        if (v < u) std::swap(u, v);
        return (Key(u) << 32) | Key(v);
    }
    static Edge decode(Key k) { return {int(k >> 32), int(std::uint32_t(k))}; }
    int append(int u, int v) {
        int q = checked_size(queries_.size() + 1) - 1;
        queries_.push_back({u, v});
        return q;
    }

    // 時間軸のセグ木。各節点の辺リストを一つの連続領域に並べる。
    // 最後まで生きる辺は余白まで延ばして分割数を減らす。
    template <bool Sums, class Visit>
    void traverse(Visit&& visit) const {
        const int q = query_count();
        if (!q) return;
        std::size_t base = 1;
        while (base < std::size_t(q)) base *= 2;
        auto distribute = [&](auto emit) {
            auto cover = [&](int l, int r, Edge edge) {
                if (l >= r || edge.u == edge.v || (!Sums && edge.v < 0)) return;
                std::size_t a = base + l, b = r == q ? base * 2 : base + r;
                while (a < b) {
                    if (a & 1) emit(a++, edge);
                    if (b & 1) emit(--b, edge);
                    a >>= 1;
                    b >>= 1;
                }
            };
            for (auto& x : intervals_) cover(x.l, x.r < 0 ? q : x.r, x.edge);
            for (auto& p : active_) cover(p.second.begin, q, decode(p.first));
        };
        std::vector<std::size_t> offset(2 * base + 1);
        distribute([&](std::size_t i, Edge) { ++offset[i]; });
        for (std::size_t i = 1; i < offset.size(); ++i) offset[i] += offset[i - 1];
        std::vector<Edge> data(offset.back());
        distribute([&](std::size_t i, Edge e) { data[--offset[i]] = e; });

        RollbackUnionFind uf(n_);
        std::vector<Sum> sums;
        std::vector<std::pair<int, Sum>> undo;
        if constexpr (Sums) {
            sums = initial_;
            if (sums.empty()) sums.resize(n_);
        }
        auto walk = [&](auto&& self, std::size_t i, std::size_t l, std::size_t r) -> void {
            const auto t = uf.snapshot();
            const auto saved = undo.size();
            for (auto j = offset[i]; j < offset[i + 1]; ++j) {
                auto [u, v] = data[j];
                if constexpr (Sums) {
                    if (v < 0) {
                        int a = uf.root(u);
                        undo.emplace_back(a, sums[a]);
                        sums[a] += values_[~v];
                    } else {
                        auto [a, b] = uf.merge_info(u, v);
                        if (b >= 0) {
                            undo.emplace_back(a, sums[a]);
                            sums[a] += sums[b];
                        }
                    }
                } else {
                    uf.merge(u, v);
                }
            }
            if (r - l == 1) {
                visit(int(l), std::as_const(uf), std::as_const(sums));
            } else {
                std::size_t m = (l + r) / 2;
                self(self, i * 2, l, m);
                if (m < std::size_t(q)) self(self, i * 2 + 1, m, r);
            }
            if constexpr (Sums) {
                while (undo.size() > saved) {
                    sums[undo.back().first] = undo.back().second;
                    undo.pop_back();
                }
            }
            uf.rollback(t);
        };
        walk(walk, 1, 0, base);
    }

public:
    explicit OfflineDynamicConnectivity(int n = 0) : n_(n) {
        if (n < 0) throw std::length_error("OfflineDynamicConnectivity: negative size");
    }
    explicit OfflineDynamicConnectivity(std::vector<Sum> values)
        : n_(checked_size(values.size())), initial_(std::move(values)) {}
    int vertex_count() const { return n_; }
    int query_count() const { return int(queries_.size()); }

    void add_edge(int u, int v) {
        auto& x = active_[key(u, v)];
        if (x.count == std::numeric_limits<int>::max())
            throw std::length_error("OfflineDynamicConnectivity: too many copies");
        if (x.count++ == 0) x.begin = query_count();
    }
    // 存在しない辺では何もせず false を返す。多重辺は 1 本だけ消す。
    bool remove_edge(int u, int v) {
        auto it = active_.find(key(u, v));
        if (it == active_.end()) return false;
        if (--it->second.count == 0) {
            int t = it->second.begin;
            if (t < query_count() && u != v) intervals_.push_back({t, query_count(), {u, v}});
            active_.erase(it);
        }
        return true;
    }
    void add_value(int v, Sum delta) {
        check(v);
        int i = checked_size(values_.size() + 1) - 1;
        values_.push_back(delta);
        intervals_.push_back({query_count(), -1, {v, ~i}});
    }
    int query(int u, int v) { check(u); check(v); return append(u, v); }
    int query_size(int v) { check(v); return append(v, -1); }
    int query_component_count() { return append(-1, -1); }
    int query_sum(int v) { check(v); need_sums_ = true; return append(v, -2); }

    // 登録順で visit(問い合わせ番号, const RollbackUnionFind&) を呼ぶ。
    template <class Visit>
    void for_each_query(Visit&& visit) const {
        traverse<false>([&](int i, const auto& uf, const auto&) { visit(i, uf); });
    }
    std::vector<Sum> solve() const {
        std::vector<Sum> ans(queries_.size());
        auto answer = [&](int i, const RollbackUnionFind& uf, const std::vector<Sum>& sums) {
            auto [u, v] = queries_[i];
            if (u < 0) ans[i] = Sum(uf.component_count());
            else if (v >= 0) ans[i] = Sum(uf.same(u, v));
            else if (v == -1) ans[i] = Sum(uf.size(u));
            else ans[i] = sums[uf.root(u)];
        };
        if (need_sums_) traverse<true>(answer);
        else traverse<false>(answer);
        return ans;
    }
};

#endif // MKREEM_OFFLINE_DYNAMIC_CONNECTIVITY_HPP
