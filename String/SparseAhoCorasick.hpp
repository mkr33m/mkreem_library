#ifndef SparseAhoCorasick_HPP
#define SparseAhoCorasick_HPP

#include <functional>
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
    static constexpr bool dense = false;
    // slot は子なしなら 0、子が 1 個ならその頂点番号、分岐なら map の添字の補数。
    struct Row { int slot = 0, count = 0; };
    std::vector<Row> rows{1};
    std::vector<Key> incoming;
    std::vector<std::map<Key, int>> forks;

    // 整数の辺が小区間に密集した分岐だけ、探索を配列参照に置き換える。
    struct Table { std::uint64_t base; std::vector<int> next; };
    std::vector<Table> tables;
    void prepare() {
        if constexpr (std::is_integral_v<Key> && sizeof(Key) <= 8) {
            tables.resize(forks.size());
            for (std::size_t i = 0; i < forks.size(); ++i) {
                auto& m = forks[i];
                if (m.size() < 8) continue;
                auto& t = tables[i];
                t.base = std::uint64_t(m.begin()->first);
                const auto span = std::uint64_t(m.rbegin()->first) - t.base;
                if (span >= 2 * m.size()) continue;
                t.next.assign(span + 1, -1);
                for (const auto& [c, u] : m) t.next[std::uint64_t(c) - t.base] = u;
                m.clear();
            }
        }
    }

    void reserve(int n) {
        rows.reserve(n);
        incoming.reserve(n);
    }
    static bool valid(const Key&) { return true; }
    bool same(int u, const Key& c) const {
        const auto& x = incoming[u - 1];
        std::less<Key> lt;
        return !lt(c, x) && !lt(x, c);
    }
    int edge(int v, const Key& c) const {
        const int k = rows[v].slot;
        if (k >= 0) return k && same(k, c) ? k : -1;
        if constexpr (std::is_integral_v<Key> && sizeof(Key) <= 8) {
            if (!tables.empty() && !tables[~k].next.empty()) {
                const auto& t = tables[~k];
                auto i = std::uint64_t(c) - t.base;
                return i < t.next.size() ? t.next[i] : -1;
            }
        }
        const auto& row = forks[~k];
        auto it = row.find(c);
        return it == row.end() ? -1 : it->second;
    }
    int insert(int v, const Key& c) {
        if (rows.size() == INT_MAX) throw std::length_error("SparseAhoCorasick states");
        const int u = int(rows.size());
        int& k = rows[v].slot;
        if (k == 0) {
            k = u;
        } else {
            if (k > 0) {
                if (same(k, c)) return k;
                forks.emplace_back();
                forks.back().emplace(incoming[k - 1], k);
                k = ~int(forks.size() - 1);
            }
            auto result = forks[~k].try_emplace(c, u);
            if (!result.second) return result.first->second;
        }
        incoming.push_back(c);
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
        neighbors(v, [&](int u) {
            fail[u] = v ? go(fail[v], incoming[u - 1], fail) : 0;
            order.push_back(u);
        });
    }
    template<class F>
    void neighbors(int v, F f) const {
        int k = rows[v].slot;
        if (k > 0) f(k);
        if (k < 0) {
            if (!tables.empty()) for (int u : tables[~k].next) if (u >= 0) f(u);
            for (const auto& e : forks[~k]) f(e.second);
        }
    }
};
} // namespace aho_corasick_detail

template<class Key = long long, class Mapper = aho_corasick_detail::AsKey<Key>>
struct SparseAhoCorasick : aho_corasick_detail::Automaton<aho_corasick_detail::Sparse<Key>, false, Mapper> {
    using Base = aho_corasick_detail::Automaton<aho_corasick_detail::Sparse<Key>, false, Mapper>;
    using Base::Base;
};

#endif // SparseAhoCorasick_HPP
