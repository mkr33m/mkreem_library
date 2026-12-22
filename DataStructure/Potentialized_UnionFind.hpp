#ifndef Potentialized_UnionFind_HPP
#define Potentialized_UnionFind_HPP

#include <algorithm>
#include <cassert>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

enum class PotentialMergeResult { merged, already_satisfied, contradiction };

namespace potentialized_uf_detail {

template<class T>
struct Additive {
    using S = T;
    // 符号付き整数でも、最終結果が収まる式の途中で符号付きオーバーフローを起こさない。
    static S op(const S& a, const S& b) {
        if constexpr (std::is_integral_v<S> && std::is_signed_v<S>) {
            using U = std::make_unsigned_t<S>;
            return static_cast<S>(U(a) + U(b));
        } else {
            return a + b;
        }
    }
    static S e() { return S(0); }
    static S inv(const S& a) {
        if constexpr (std::is_integral_v<S> && std::is_signed_v<S>) {
            using U = std::make_unsigned_t<S>;
            return static_cast<S>(U(0) - U(a));
        } else {
            return -a;
        }
    }
};

template<class T>
struct Xor {
    using S = T;
    static S op(const S& a, const S& b) { return a ^ b; }
    static S e() { return S(0); }
    static S inv(const S& a) { return a; }
};

// w_x = p(root(x))^{-1} p(x), delta = p(v)^{-1} p(u)。
// root(u) を root(v) の子にするとき w_v delta w_u^{-1}、逆向きならその逆元。
template<class Group>
inline typename Group::S link_weight(const typename Group::S& wu, const typename Group::S& wv,
                                     const typename Group::S& delta, bool reverse) {
    auto a = Group::op(wv, delta);
    return reverse ? Group::op(wu, Group::inv(a)) : Group::op(a, Group::inv(wu));
}

struct Empty {
    void join(int, int) {}
};

struct Conflicts {
    std::vector<unsigned char> bad;
    int count = 0;

    void mark(int r) {
        if (!bad[r]) {
            bad[r] = 1;
            ++count;
        }
    }
    void join(int parent, int child) {
        if (bad[child]) {
            --count;
            mark(parent);
        }
    }
};

template<class Group, class Extra>
class Base : private Extra {
public:
    using S = typename Group::S;
    using MergeResult = PotentialMergeResult;

private:
    std::vector<int> parent_or_size_;
    std::vector<S> weight_; // 根なら単位元、他は p(parent)^{-1} p(v)
    int components_ = 0;

    void link(int u, int v, int a, int b, const S& delta) {
        bool reverse = parent_or_size_[a] < parent_or_size_[b];
        if (reverse) std::swap(a, b);
        weight_[a] = link_weight<Group>(weight_[u], weight_[v], delta, reverse);
        extra().join(b, a);
        parent_or_size_[b] += parent_or_size_[a];
        parent_or_size_[a] = b;
        --components_;
    }

protected:
    Extra& extra() { return *this; }
    const Extra& extra() const { return *this; }

    void init(int n) {
        if (n < 0) throw std::length_error("Potentialized_UnionFind: negative size");
        parent_or_size_.assign(n, -1);
        weight_.assign(n, Group::e());
        components_ = n;
    }

    S difference(int u, int v) const {
        return Group::op(Group::inv(weight_[v]), weight_[u]);
    }

public:
    int root(int v) {
        int p = parent_or_size_[v];
        if (p < 0) return v;
        if (parent_or_size_[p] < 0) return p;
        int r = root(p);
        weight_[v] = Group::op(weight_[p], weight_[v]);
        return parent_or_size_[v] = r;
    }

    int leader(int v) { return root(v); }
    std::pair<int, S> find(int v) {
        int r = root(v);
        return {r, weight_[v]};
    }
    bool same(int u, int v) { return root(u) == root(v); }
    int size(int v) { return -parent_or_size_[root(v)]; }
    int component_count() const { return components_; }

    S weight(int v) {
        root(v);
        return weight_[v];
    }
    S potential(int v) { return weight(v); }

    // 同一成分が前提。assert を無効にしても経路圧縮は必ず行う。
    S weight(int u, int v) {
        [[maybe_unused]] int a = root(u), b = root(v);
        assert(a == b);
        return difference(u, v);
    }
    S diff(int u, int v) { return weight(u, v); }
    std::optional<S> try_diff(int u, int v) {
        if (!same(u, v)) return std::nullopt;
        return difference(u, v);
    }

    // 従来通り、成分を結合したときだけ true。S の等値比較は不要。
    bool merge(int u, int v, S delta) {
        int a = root(u), b = root(v);
        if (a == b) return false;
        link(u, v, a, b, delta);
        return true;
    }
    bool consistent(int u, int v, const S& delta) {
        return !same(u, v) || difference(u, v) == delta;
    }
    MergeResult try_merge(int u, int v, const S& delta) {
        int a = root(u), b = root(v);
        if (a == b) {
            return difference(u, v) == delta ? MergeResult::already_satisfied
                                             : MergeResult::contradiction;
        }
        link(u, v, a, b, delta);
        return MergeResult::merged;
    }
    bool add_constraint(int u, int v, const S& delta) {
        return try_merge(u, v, delta) != MergeResult::contradiction;
    }

    std::vector<int> roots() const {
        std::vector<int> res;
        res.reserve(components_);
        for (int i = 0; i < int(parent_or_size_.size()); ++i) {
            if (parent_or_size_[i] < 0) res.push_back(i);
        }
        return res;
    }
    std::vector<std::vector<int>> groups() {
        int n = int(parent_or_size_.size());
        std::vector<int> index(n);
        std::vector<std::vector<int>> res;
        res.reserve(components_);
        for (int i = 0; i < n; ++i) {
            if (parent_or_size_[i] < 0) {
                index[i] = int(res.size());
                res.emplace_back().reserve(-parent_or_size_[i]);
            }
        }
        for (int i = 0; i < n; ++i) res[index[root(i)]].push_back(i);
        return res;
    }
    std::vector<S> potentials() {
        for (int i = 0; i < int(weight_.size()); ++i) root(i);
        return weight_;
    }
};

} // namespace potentialized_uf_detail

template<class Group>
struct Potentialized_UnionFind
    : potentialized_uf_detail::Base<Group, potentialized_uf_detail::Empty> {
    Potentialized_UnionFind(int n = 0) { reset(n); }
    void reset(int n) { this->init(n); }
};

template<class T = long long>
using PotentialAdditiveGroup = potentialized_uf_detail::Additive<T>;
template<class T = int>
using PotentialXorGroup = potentialized_uf_detail::Xor<T>;
template<class T = long long>
using WeightedUnionFind = Potentialized_UnionFind<PotentialAdditiveGroup<T>>;
template<class T = int>
using XorUnionFind = Potentialized_UnionFind<PotentialXorGroup<T>>;
using ParityUnionFind = XorUnionFind<unsigned char>;

// record_constraint は矛盾を成分に記録する。通常の add_constraint は従来通り棄却する。
// 矛盾成分での diff 等は、結合に使った辺からなる森に対する値。
template<class Group>
struct TrackingPotentializedUnionFind
    : potentialized_uf_detail::Base<Group, potentialized_uf_detail::Conflicts> {
    explicit TrackingPotentializedUnionFind(int n = 0) { reset(n); }
    void reset(int n) {
        this->init(n);
        this->extra().bad.assign(n, 0);
        this->extra().count = 0;
    }
    bool record_constraint(int u, int v, const typename Group::S& delta) {
        bool accepted = this->add_constraint(u, v, delta);
        int r = this->root(u);
        if (!accepted) this->extra().mark(r);
        return !this->extra().bad[r];
    }
    bool is_consistent(int v) { return !this->extra().bad[this->root(v)]; }
    bool all_consistent() const { return this->extra().count == 0; }
    int inconsistent_component_count() const { return this->extra().count; }
};

#endif // Potentialized_UnionFind_HPP
