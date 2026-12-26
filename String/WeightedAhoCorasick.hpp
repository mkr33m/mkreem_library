#ifndef WeightedAhoCorasick_HPP
#define WeightedAhoCorasick_HPP

#include "AhoCorasick.hpp"
#include "../ac-library/atcoder/fenwicktree.hpp"

// 固定辞書の各登録に重みを与える。失敗木の部分木加算を差分の Fenwick Tree で管理。
template<int siz, int base, class T = long long>
class WeightedAhoCorasick {
    using AC = AhoCorasick<siz, base>;
    // 符号付き整数の差や最小値の符号反転も符号なしで計算する。
    using U = atcoder::internal::to_unsigned_t<T>;
    AC ac;
    std::vector<U> delta;
    std::vector<T> weights;
    std::vector<bool> enabled;
    bool built = false;

    void apply(int id, U change) {
        auto [l, r] = ac.subtree_range(ac.getID(id));
        // 0-indexed Fenwick Tree で l から初めて r 以上に進んだ節点は
        // r も覆う。そこから先は両端の差分が相殺するので更新しない。
        for (; l < r; l |= l + 1) delta[l] += change;
        const int stop = std::min(l, ac.size());
        for (; r < stop; r |= r + 1) delta[r] += U(0) - change;
    }
public:
    const AC& automaton() const { return ac; }
    int size() const { return int(weights.size()); }
    void reserve_nodes(int n) { ac.reserve_nodes(n); }
    template<class S>
    int add(const S& s, T weight = T(1)) {
        assert(!built);
        const int id = ac.add(s);
        weights.push_back(weight);
        enabled.push_back(true);
        return id;
    }
    void build() {
        assert(!built);
        ac.build();
        delta.resize(ac.size());
        for (int i = 0; i < size(); ++i) if (enabled[i]) apply(i, U(weights[i]));
        built = true;
    }
    T weight(int id) const { return weights[id]; }
    bool is_enabled(int id) const { return enabled[id]; }
    void set_weight(int id, T value) {
        if (built && enabled[id]) apply(id, U(value) - U(weights[id]));
        weights[id] = value;
    }
    void add_weight(int id, T diff) { set_weight(id, T(U(weights[id]) + U(diff))); }
    void set_enabled(int id, bool on) {
        if (enabled[id] == on) return;
        if (built) apply(id, on ? U(weights[id]) : U(0) - U(weights[id]));
        enabled[id] = on;
    }
    void enable(int id) { set_enabled(id, true); }
    void disable(int id) { set_enabled(id, false); }
    T score(int v) const {
        assert(built);
        U sum = 0;
        for (int i = ac.subtree_range(v).first + 1; i; i &= i - 1) sum += delta[i - 1];
        return T(sum);
    }
    template<class S>
    T count(const S& s) const {
        int v = 0;
        U result = U(score(0));
        for (auto x : aho_corasick_detail::sequence(s)) {
            v = ac.step(v, x);
            result += U(score(v));
        }
        return T(result);
    }
};

#endif // WeightedAhoCorasick_HPP
