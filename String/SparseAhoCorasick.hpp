#ifndef SparseAhoCorasick_HPP
#define SparseAhoCorasick_HPP

#include <map>
#include "AhoCorasick.hpp"

namespace aho_corasick_detail {
template<class Key>
struct AsKey {
    template<class T>
    Key operator()(T x) const {
        if constexpr (std::is_same_v<T, char>) return Key(static_cast<unsigned char>(x));
        else return Key(x);
    }
};

template<class Key>
struct Sparse {
    using Symbol = Key;
    struct Row {
        std::map<Key, int> next;
        int count = 0;
    };
    std::vector<Row> rows{1};

    static bool valid(const Key&) { return true; }

    int edge(int v, const Key& c) const {
        const auto& row = rows[v].next;
        auto it = row.find(c);
        return it == row.end() ? -1 : it->second;
    }
    int insert(int v, const Key& c) {
        if (rows.size() == INT_MAX) throw std::length_error("SparseAhoCorasick states");
        const int u = int(rows.size());
        auto result = rows[v].next.emplace(c, u);
        if (!result.second) return result.first->second;
        rows.emplace_back();
        return u;
    }
    // 補完した遷移は記録しない。本文を連続して読む間の失敗回数は本文長以下。
    int go(int v, const Key& c, const std::vector<int>& fail) const {
        for (;;) {
            int u = edge(v, c);
            if (u >= 0) return u;
            if (!v) return 0;
            v = fail[v];
        }
    }
    void complete(int v, std::vector<int>& fail, std::vector<int>& order) {
        for (const auto& [c, u] : rows[v].next) {
            fail[u] = v ? go(fail[v], c, fail) : 0;
            order.push_back(u);
        }
    }
    template<class F>
    void neighbors(int v, F f) const {
        for (const auto& e : rows[v].next) f(e.second);
    }
};
} // namespace aho_corasick_detail

template<class Key = long long, class Mapper = aho_corasick_detail::AsKey<Key>>
struct SparseAhoCorasick : aho_corasick_detail::Automaton<aho_corasick_detail::Sparse<Key>, false, Mapper> {
    using Base = aho_corasick_detail::Automaton<aho_corasick_detail::Sparse<Key>, false, Mapper>;
    using Base::Base;
};

#endif // SparseAhoCorasick_HPP
