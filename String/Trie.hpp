#ifndef Trie_HPP
#define Trie_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <vector>
#include "detail/sequence_view.hpp"

// [Base, Base + Alphabet) の記号からなる文字列の多重集合。空文字列も登録可。
template<int Alphabet = 26, int Base = 'a'>
class Trie {
    static_assert(Alphabet > 0);
    struct Node {
        std::array<int, Alphabet> next{};
        int pass = 0, terminal = 0;
    };
    std::vector<Node> nodes{1};
    int distinct = 0, free_head = 0, free_count = 0;

    template<class T>
    static int symbol(T x) {
        // char の符号にかかわらず Trie<256, 0> で 1 バイト全域を扱える。
        if constexpr (std::is_same_v<T, char>) return symbol(static_cast<unsigned char>(x));
        const auto i = static_cast<unsigned long long>(x) - static_cast<unsigned long long>(Base);
        return i < Alphabet ? int(i) : -1;
    }
    int allocate() {
        if (free_head) {
            const int v = free_head;
            free_head = nodes[v].terminal;
            nodes[v] = Node{};
            --free_count;
            return v;
        }
        nodes.emplace_back();
        return int(nodes.size()) - 1;
    }
    template<class S>
    int find(const S& a) const {
        int v = 0;
        for (auto x : a) {
            const int c = symbol(x);
            if (c < 0 || !(v = nodes[v].next[c])) return -1;
        }
        return v;
    }
    template<class S, class F>
    int walk(const S& s, F f) const {
        int v = 0, len = 0;
        f(0, nodes[0]);
        for (auto x : mkreem_sequence_detail::view(s)) {
            const int c = symbol(x);
            if (c < 0 || !(v = nodes[v].next[c])) break;
            f(++len, nodes[v]);
        }
        return len;
    }

public:
    Trie() = default;
    explicit Trie(std::size_t length) { reserve(length); }
    // 根を除いたノード数（総文字数で上から見積もれる）。
    void reserve(std::size_t length) {
        if (length >= INT_MAX) throw std::length_error("Trie too large");
        nodes.reserve(length + 1);
    }
    void clear() {
        nodes.clear();
        nodes.emplace_back();
        distinct = free_head = free_count = 0;
    }
    int size() const { return nodes[0].pass; }
    int distinct_size() const { return distinct; }
    bool empty() const { return !size(); }

    // copies 個加えた後の s の個数。挿入する記号はすべて範囲内に限る。
    template<class S>
    int insert(const S& s, int copies = 1) {
        assert(copies > 0 && copies <= INT_MAX - size());
        const auto& a = mkreem_sequence_detail::view(s);
        const int n = mkreem_sequence_detail::length(a);
        // 最初に容量を確保しておき、経路を辿っている間の再確保を避ける。
        const std::size_t upper = nodes.size() - free_count + n;
        if (upper > nodes.capacity()) {
            int v = 0, matched = 0;
            for (auto x : a) {
                const int c = symbol(x);
                assert(c >= 0);
                if (!(v = nodes[v].next[c])) break;
                ++matched;
            }
            const auto need = upper - matched;
            if (need > INT_MAX) throw std::length_error("Trie too large");
            if (need > nodes.capacity()) {
                nodes.reserve(std::max(need, std::min<std::size_t>(INT_MAX, 2 * nodes.capacity())));
            }
        }
        int v = 0;
        nodes[0].pass += copies;
        for (auto x : a) {
            const int c = symbol(x);
            assert(c >= 0);
            int& u = nodes[v].next[c];
            if (!u) u = allocate();
            v = u;
            nodes[v].pass += copies;
        }
        if (!nodes[v].terminal) ++distinct;
        return nodes[v].terminal += copies;
    }

    // copies 個まで削除し、実際に消した個数を返す。
    template<class S>
    int erase(const S& s, int copies = 1) {
        assert(copies >= 0);
        const auto& a = mkreem_sequence_detail::view(s);
        const int end = find(a);
        if (end < 0) return 0;
        copies = std::min(copies, nodes[end].terminal);
        if (!copies) return 0;
        if (!(nodes[end].terminal -= copies)) --distinct;
        int v = 0;
        nodes[0].pass -= copies;
        for (auto x : a) {
            int& child = nodes[v].next[symbol(x)];
            v = child;
            if (!(nodes[v].pass -= copies)) {
                child = 0;
                nodes[v].terminal = free_head;
                free_head = v;
                ++free_count;
            }
        }
        return copies;
    }
    template<class S>
    int erase_all(const S& s) { return erase(s, INT_MAX); }
    template<class S>
    int count(const S& s) const {
        const int v = find(mkreem_sequence_detail::view(s));
        return v < 0 ? 0 : nodes[v].terminal;
    }
    template<class S>
    bool contains(const S& s) const { return count(s) > 0; }

    // s を接頭辞に持つ登録文字列の個数。
    template<class S>
    int count_prefix(const S& s) const {
        const int v = find(mkreem_sequence_detail::view(s));
        return v < 0 ? 0 : nodes[v].pass;
    }
    // 登録されている s の接頭辞を短い順に f(長さ, 個数) に渡す。
    template<class S, class F>
    void for_each_prefix(const S& s, F&& f) const {
        walk(s, [&](int len, const Node& node) {
            if (node.terminal) f(len, node.terminal);
        });
    }
    template<class S>
    int longest_prefix(const S& s) const {
        int ans = -1;
        for_each_prefix(s, [&](int len, int) { ans = len; });
        return ans;
    }
    template<class S>
    int max_lcp(const S& s) const {
        return walk(s, [](int, const Node&) {});
    }
    template<class S>
    long long lcp_sum(const S& s) const {
        long long ans = 0;
        walk(s, [&](int len, const Node& node) { if (len) ans += node.pass; });
        return ans;
    }
};

#endif // Trie_HPP
