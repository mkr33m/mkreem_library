#ifndef UF_ComponentSum_HPP
#define UF_ComponentSum_HPP

#include "UnionFind.hpp"
#include <cassert>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace uf_component_detail {
// 従来の UF_ComponentSum<Op>(n, op) は根を受け取るコールバック。
template <class T>
using DefaultCombine = std::conditional_t<std::is_invocable_v<T&, int&, int&>, void, std::plus<T>>;

struct NoRemove {};
template <class T, class Combine>
using DefaultRemove = std::conditional_t<std::is_same_v<Combine, std::plus<T>>, std::minus<T>, NoRemove>;

// int の入力配列や初期値 0 から推論したときも和は 64 bit で持つ。
template <class T>
using SumType = std::conditional_t<std::is_integral_v<T> && (sizeof(T) < sizeof(long long)), long long, T>;

inline int checked_size(std::size_t n) {
    if (n > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::length_error("UF_ComponentSum: too many vertices");
    return static_cast<int>(n);
}
} // namespace uf_component_detail

// 頂点の値と成分の集約値を分け、併合後の非代表頂点にも更新できるようにする。
// 基底クラス経由の併合で集約値の更新を飛ばさないよう、照会だけを公開する。
template <class T = long long, class Combine = uf_component_detail::DefaultCombine<T>,
          class Remove = uf_component_detail::DefaultRemove<T, Combine>>
class UF_ComponentSum : private UnionFind {
    std::vector<T> values_, totals_;
    Combine combine_;
    Remove remove_;

    template <class F>
    std::pair<int, int> merge_impl(int u, int v, F&& on_merge) {
        auto result = UnionFind::merge_info(u, v);
        auto [keep, absorbed] = result;
        if (absorbed != -1) {
            const auto& before = totals_;
            on_merge(before[keep], before[absorbed]);
            totals_[keep] = combine_(before[keep], before[absorbed]);
        }
        return result;
    }

public:
    using UnionFind::vertex_count;
    using UnionFind::component_count;
    using UnionFind::connected;
    using UnionFind::is_root;
    using UnionFind::root;
    using UnionFind::leader;
    using UnionFind::same;
    using UnionFind::size;
    using UnionFind::roots;
    using UnionFind::component_ids;
    using UnionFind::groups;

    explicit UF_ComponentSum(int n = 0, T initial = T{}, Combine combine = {}, Remove remove = {})
        : UnionFind(n), values_(n, initial), totals_(values_),
          combine_(std::move(combine)), remove_(std::move(remove)) {}

    explicit UF_ComponentSum(std::vector<T> a, Combine combine = {}, Remove remove = {})
        : UnionFind(uf_component_detail::checked_size(a.size())),
          values_(std::move(a)), totals_(values_),
          combine_(std::move(combine)), remove_(std::move(remove)) {}

    explicit UF_ComponentSum(std::initializer_list<T> a, Combine combine = {}, Remove remove = {})
        : UnionFind(uf_component_detail::checked_size(a.size())),
          values_(a), totals_(values_),
          combine_(std::move(combine)), remove_(std::move(remove)) {}

    // 名前付きの initializer_list<int> 自体は initializer_list<long long> に変換できない。
    template <class U, std::enable_if_t<!std::is_same_v<U, T> &&
                                       std::is_same_v<T, uf_component_detail::SumType<U>>, int> = 0>
    explicit UF_ComponentSum(std::initializer_list<U> a)
        : UnionFind(uf_component_detail::checked_size(a.size())),
          values_(a.begin(), a.end()), totals_(values_), combine_(), remove_() {}

    template <class U>
    explicit UF_ComponentSum(const std::vector<U>& a, Combine combine = {}, Remove remove = {})
        : UnionFind(uf_component_detail::checked_size(a.size())),
          values_(a.begin(), a.end()), totals_(values_),
          combine_(std::move(combine)), remove_(std::move(remove)) {}

    std::pair<int, int> merge_info(int u, int v) {
        return merge_impl(u, v, [](const auto&, const auto&) {});
    }

    // 併合が成立したときだけ、両成分の併合前の値を渡す。
    template <class F>
    bool merge_with(int u, int v, F&& on_merge) {
        return merge_impl(u, v, std::forward<F>(on_merge)).second != -1;
    }

    bool merge(int u, int v) { return merge_info(u, v).second != -1; }
    bool unite(int u, int v) { return merge(u, v); }

    T value(int v) const {
        assert(0 <= v && v < vertex_count());
        return values_[v];
    }
    T get(int v) { return totals_[root(v)]; }
    T sum(int v) { return get(v); }
    T operator[](int v) { return get(v); }

    // combine は可換かつ結合的。頂点と成分の各々に x を一度だけ合成する。
    void apply(int v, T x) {
        int r = root(v);
        values_[v] = combine_(values_[v], x);
        totals_[r] = combine_(totals_[r], x);
    }
    void add(int v, T x) { apply(v, std::move(x)); }

    // 代入には古い値の寄与を取り消せる演算が必要。
    void set(int v, T x) {
        int r = root(v);
        const T old = values_[v];
        if constexpr (std::numeric_limits<T>::is_integer && std::numeric_limits<T>::is_signed &&
                      std::is_same_v<Combine, std::plus<T>> && std::is_same_v<Remove, std::minus<T>>) {
            // 同符号なら差が収まる。異符号なら中間値が更新前後の和の間に収まる。
            if ((old < 0) == (x < 0)) totals_[r] += x - old;
            else totals_[r] = (totals_[r] - old) + x;
        } else {
            static_assert(std::is_invocable_r_v<T, Remove&, T, T>,
                          "set requires remove(total, old_value)");
            totals_[r] = combine_(remove_(totals_[r], old), x);
        }
        values_[v] = std::move(x);
    }

    std::vector<T> sums() const {
        std::vector<T> res;
        res.reserve(component_count());
        for (int v = 0; v < vertex_count(); ++v)
            if (is_root(v)) res.push_back(totals_[v]);
        return res;
    }

    int add_vertex(T x = T{}) {
        if (vertex_count() == std::numeric_limits<int>::max())
            throw std::length_error("UF_ComponentSum: too many vertices");
        values_.push_back(x);
        try {
            totals_.push_back(std::move(x));
            return UnionFind::add_vertex();
        } catch (...) {
            if (totals_.size() == values_.size()) totals_.pop_back();
            values_.pop_back();
            throw;
        }
    }

    // 現在の各頂点の値を保ったまま、辺だけを取り除く。
    void reset() {
        totals_ = values_;
        UnionFind::reset();
    }
};

// 外部の配列やコンテナを操作する従来形式。追加の頂点配列は持たない。
template <class Op>
class UF_ComponentSum<Op, void, uf_component_detail::NoRemove> : public UnionFind {
    Op op_;

public:
    UF_ComponentSum(int n, const Op& op) : UnionFind(n), op_(op) {}

    std::pair<int, int> merge_info(int u, int v) {
        auto result = UnionFind::merge_info(u, v);
        auto [keep, absorbed] = result;
        if (absorbed != -1) op_(keep, absorbed);
        return result;
    }

    bool merge(int u, int v) { return merge_info(u, v).second != -1; }
    bool unite(int u, int v) { return merge(u, v); }
};

template <class T>
UF_ComponentSum(int, T) -> UF_ComponentSum<uf_component_detail::SumType<T>>;
template <class T>
UF_ComponentSum(std::vector<T>) -> UF_ComponentSum<uf_component_detail::SumType<T>>;
template <class T>
UF_ComponentSum(std::initializer_list<T>) -> UF_ComponentSum<uf_component_detail::SumType<T>>;
// uf{a} でも配列 a 全体を 1 頂点の値として推論しない。
template <class T>
UF_ComponentSum(std::initializer_list<std::vector<T>>) -> UF_ComponentSum<uf_component_detail::SumType<T>>;
template <class T>
UF_ComponentSum(std::initializer_list<std::initializer_list<T>>) -> UF_ComponentSum<uf_component_detail::SumType<T>>;

#endif // UF_ComponentSum_HPP
