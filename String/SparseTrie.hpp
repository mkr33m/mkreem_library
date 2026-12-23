#ifndef SparseTrie_HPP
#define SparseTrie_HPP

#include <algorithm>
#include <cassert>
#include <climits>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>
#include "detail/sequence_view.hpp"

// 実在する遷移だけを持つトライ木。1 本だけなら直接、複数なら圧縮二分木で引く。
template<int Alphabet = 256, int Base = 0>
class SparseTrie {
    static_assert(Alphabet > 0);
    // next は 0 が空、正なら子の番号、負なら分岐番号のビット反転。
    struct Node {
        int symbol, next, pass, terminal;
    };
    struct Branch {
        int split, child[2];
    };
    std::vector<Node> nodes{1};
    std::vector<Branch> branches;
    int distinct = 0, free_node = 0, free_branch = 0, free_count = 0;

    template<class T>
    static int symbol(T x) {
        if constexpr (std::is_same_v<T, char>) return symbol(static_cast<unsigned char>(x));
        // unsigned の大きな値を負の Base 側へ折り返さない。
        if constexpr (!std::numeric_limits<T>::is_signed && sizeof(T) >= sizeof(long long))
            if (x > UINT_MAX) return -1;
        if constexpr (sizeof(T) > sizeof(long long) && std::numeric_limits<T>::is_signed)
            if (x < INT_MIN || x > UINT_MAX) return -1;
        const auto value = static_cast<long long>(x);
        if (value < Base || value >= static_cast<long long>(Base) + Alphabet) return -1;
        return int(value - Base);
    }
    static int high_bit(unsigned x) {
        assert(x);
#if defined(__GNUC__) || defined(__clang__)
        return 1 << (sizeof(unsigned) * CHAR_BIT - 1 - __builtin_clz(x));
#else
        unsigned bit = 1;
        while (x >>= 1) bit <<= 1;
        return int(bit);
#endif
    }
    int allocate(int c) {
        if (free_node) {
            const int v = free_node;
            free_node = nodes[v].terminal;
            nodes[v] = {c, 0, 0, 0};
            --free_count;
            return v;
        }
        nodes.push_back({c, 0, 0, 0});
        return int(nodes.size()) - 1;
    }
    int branch(Branch b) {
        if (free_branch) {
            const int id = free_branch;
            free_branch = branches[~id].child[0];
            branches[~id] = b;
            return id;
        }
        branches.push_back(b);
        return ~int(branches.size() - 1);
    }
    int child(int v, int c) const {
        if (c < 0) return 0;
        int i = nodes[v].next;
        while (i < 0) {
            const Branch& b = branches[~i];
            i = b.child[c >= b.split];
        }
        return i && nodes[i].symbol == c ? i : 0;
    }
    int ensure_child(int v, int c) {
        int parent = 0, side = 0, i = nodes[v].next;
        while (i < 0) {
            const Branch& b = branches[~i];
            // 分岐の範囲は [split - bit, split + bit)。範囲外なら上に分岐を挿す。
            const int bit = b.split & -b.split;
            if (unsigned(c ^ b.split) >= 2u * bit) break;
            parent = i;
            side = c >= b.split;
            i = b.child[side];
        }
        if (i > 0 && nodes[i].symbol == c) return i;
        const int u = allocate(c);
        int next = u;
        if (i) {
            const int key = i > 0 ? nodes[i].symbol : branches[~i].split;
            const int bit = high_bit(c ^ key);
            const int split = (key & -bit) | bit;
            next = branch({split, {c < split ? u : i, c < split ? i : u}});
        }
        if (parent) branches[~parent].child[side] = next;
        else nodes[v].next = next;
        return u;
    }
    // 事前に存在を確認済み。枝が消えたら直上の分岐を潰す。
    int erase_child(int v, int c, int copies) {
        int* link = &nodes[v].next;
        int* parent = nullptr;
        int side = 0;
        while (*link < 0) {
            Branch& b = branches[~*link];
            parent = link;
            side = c >= b.split;
            link = &b.child[side];
        }
        const int u = *link;
        if (!(nodes[u].pass -= copies)) {
            if (parent) {
                const int id = *parent;
                Branch& b = branches[~id];
                *parent = b.child[!side];
                b.child[0] = free_branch;
                free_branch = id;
            } else {
                *link = 0;
            }
            nodes[u].terminal = free_node;
            free_node = u;
            ++free_count;
        }
        return u;
    }
    template<class S>
    int find(const S& a) const {
        int v = 0;
        for (auto x : a)
            if (!(v = child(v, symbol(x)))) return -1;
        return v;
    }
    template<class S, class F>
    int walk(const S& s, F f) const {
        int v = 0, len = 0;
        f(0, nodes[0]);
        for (auto x : mkreem_sequence_detail::view(s)) {
            if (!(v = child(v, symbol(x)))) break;
            f(++len, nodes[v]);
        }
        return len;
    }

public:
    SparseTrie() = default;
    explicit SparseTrie(std::size_t length) { reserve(length); }
    void reserve(std::size_t length) {
        if (length >= INT_MAX) throw std::length_error("SparseTrie too large");
        nodes.reserve(length + 1);
    }
    void clear() {
        nodes.clear();
        nodes.emplace_back();
        branches.clear();
        distinct = free_node = free_branch = free_count = 0;
    }
    int size() const { return nodes[0].pass; }
    int distinct_size() const { return distinct; }
    bool empty() const { return !size(); }

    template<class S>
    int insert(const S& s, int copies = 1) {
        assert(copies > 0 && copies <= INT_MAX - size());
        const auto& a = mkreem_sequence_detail::view(s);
        const int n = mkreem_sequence_detail::length(a);
        // 既存の接頭辞分を除くとノード数の上限に収まる場合がある。
        const std::size_t upper = nodes.size() - free_count + n;
        if (upper > INT_MAX && nodes.size() > 1 && upper - max_lcp(a) > INT_MAX)
            throw std::length_error("SparseTrie too large");
        int v = 0;
        nodes[0].pass += copies;
        for (auto x : a) {
            const int c = symbol(x);
            assert(c >= 0);
            v = ensure_child(v, c);
            nodes[v].pass += copies;
        }
        if (!nodes[v].terminal) ++distinct;
        return nodes[v].terminal += copies;
    }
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
        for (auto x : a) v = erase_child(v, symbol(x), copies);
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
    template<class S>
    int count_prefix(const S& s) const {
        const int v = find(mkreem_sequence_detail::view(s));
        return v < 0 ? 0 : nodes[v].pass;
    }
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

#endif // SparseTrie_HPP
