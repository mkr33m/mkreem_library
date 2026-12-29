#ifndef AhoCorasick_HPP
#define AhoCorasick_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstdint>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
#include "../Others/detail/default_io.hpp"

// 固定長の遷移表に値を詰めるための座標圧縮。未知の値は -1。
template<class T>
class AhoCorasickAlphabet {
    std::vector<T> keys;
public:
    explicit AhoCorasickAlphabet(std::vector<T> values) : keys(std::move(values)) {
        std::sort(keys.begin(), keys.end());
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
        if (keys.size() > INT_MAX) throw std::length_error("AhoCorasick alphabet");
    }
    int size() const { return int(keys.size()); }
    int operator()(const T& value) const {
        auto it = std::lower_bound(keys.begin(), keys.end(), value);
        return it == keys.end() || *it != value ? -1 : int(it - keys.begin());
    }
};

template<int, int, class> class WeightedAhoCorasick;

namespace aho_corasick_detail {

template<class S>
decltype(auto) sequence(const S& s) {
    if constexpr (std::is_convertible_v<const S&, std::string_view>) return std::string_view(s);
    else return (s);
}

template<int Sigma, int Base>
struct Offset {
    template<class T>
    int operator()(T x) const {
        // char の符号に依存せず 0..255 を扱う。負の base 指定時は従来の符号を使う。
        if constexpr (std::is_same_v<T, char> && Base >= 0)
            return (*this)(static_cast<unsigned char>(x));
        else {
            static_assert(std::is_integral_v<T> && sizeof(T) <= sizeof(std::uint64_t));
            if constexpr (std::is_unsigned_v<T> && Base < 0)
                if (x > INT_MAX) return -1;
            const auto i = std::uint64_t(x) - std::uint64_t(Base);
            return i < Sigma ? int(i) : -1;
        }
    }
};

template<class T> inline constexpr bool is_offset = false;
template<int Sigma, int Base>
inline constexpr bool is_offset<Offset<Sigma, Base>> = true;

// 子が 1 個までは辺を直接置き、分岐した頂点だけ配列を持つ。
template<int Sigma>
struct Branches {
    struct Node {
        int label = -1, child = 0;
    };
    std::vector<Node> nodes{Node{}};
    std::vector<std::array<int, Sigma>> forks;

    // 根には入辺がないので 0 を「子なし」に使える。
    int lookup(int v, int c) const {
        const Node a = nodes[v];
        if (a.label == c) return a.child;
        return a.label == -2 ? forks[a.child][c] : 0;
    }
    int insert(int v, int c) {
        if (int u = lookup(v, c)) return u;
        if (nodes.size() == INT_MAX) throw std::length_error("AhoCorasick states");
        int u = int(nodes.size());
        auto& a = nodes[v];
        if (a.label == -1) {
            a = {c, u};
        } else {
            if (a.label != -2) {
                forks.emplace_back();
                forks.back()[a.label] = a.child;
                a = {-2, int(forks.size()) - 1};
            }
            forks[a.child][c] = u;
        }
        nodes.emplace_back();
        return u;
    }
};

template<int Sigma>
struct Dense {
    static_assert(Sigma > 0);
    using Symbol = int;
    static constexpr bool dense = true;
    struct Row {
        std::array<int, Sigma> next;
        int count = 0;
        Row() { next.fill(-1); }
    };
    std::vector<Row> rows{1};

    // 大きな行なら、子が高々 1 個のときに分岐を繰り返さず行全体をコピーする。
    using Label = std::conditional_t<(Sigma < 255), unsigned char, unsigned>;
    static constexpr bool hint = Sigma >= 8;
    std::vector<Label> only;
    void reserve(int n) {
        rows.reserve(n);
        if constexpr (hint) only.reserve(n);
    }
    static bool valid(int c) { return 0 <= c && c < Sigma; }
    int edge(int v, int c) const { return rows[v].next[c]; }
    int insert(int v, int c) {
        int u = edge(v, c);
        if (u >= 0) return u;
        if (rows.size() == INT_MAX) throw std::length_error("AhoCorasick states");
        u = int(rows.size());
        rows.emplace_back();
        rows[v].next[c] = u;
        if constexpr (hint) {
            only.push_back(Sigma);
            if (v) {
                auto& label = only[v - 1];
                label = label == Sigma ? unsigned(c) : Sigma + 1U;
            }
        }
        return u;
    }
    int go(int v, int c, const std::vector<int>&) const {
        return valid(c) ? edge(v, c) : 0;
    }

    // 行を初めて処理する時点では、非負の遷移先はすべて Trie の子。
    void complete(int v, std::vector<int>& fail, std::vector<int>& order) {
        auto& row = rows[v].next;
        const auto& fallback = rows[fail[v]].next;
        if constexpr (hint) {
            if (v && only[v - 1] <= Sigma) {
                const int c = int(only[v - 1]);
                if (c == Sigma) {
                    row = fallback;
                } else {
                    const int u = row[c];
                    row = fallback;
                    row[c] = u;
                    fail[u] = fallback[c];
                    order.push_back(u);
                }
                return;
            }
        }
        for (int i = 0; i < Sigma; ++i) {
            const int u = row[i];
            if (u == -1) {
                row[i] = v ? fallback[i] : 0;
            } else {
                fail[u] = v ? fallback[i] : 0;
                order.push_back(u);
            }
        }
    }
    template<class F>
    void neighbors(int v, F f) const {
        for (int u : rows[v].next) f(u);
    }
};

template<class Edges, bool Store, class Mapper>
class Automaton {
    template<int, int, class> friend class ::WeightedAhoCorasick;
    using Symbol = typename Edges::Symbol;
    struct Registration { int state, id, length; };
    Edges edges;
    Mapper encode;
    std::vector<int> ids, fail, order;
    std::vector<Registration> entries;
    int unused = 0, max_length = 0;
    bool built = false;
    // 従来の get_idxes 用。Store=false では頂点ごとの vector を作らない。
    std::vector<std::vector<int>> lists;
    // 列挙・Trie 情報・Euler Tour は、それぞれ必要になったときだけ構築する。
    mutable std::vector<int> output, first, next_entry, parents, depths, in, out;

    int& count_ref(int v) { return edges.rows[v].count; }

    template<class S>
    void insert(const S& s, int id) {
        assert(!built && id >= 0);
        if (id == INT_MAX || entries.size() == INT_MAX)
            throw std::length_error("AhoCorasick patterns");
        int v = 0, len = 0;
        for (auto x : sequence(s)) {
            const Symbol c = encode(x);
            if (!Edges::valid(c)) throw std::out_of_range("AhoCorasick symbol");
            v = edges.insert(v, c);
            ++len;
        }
        if (id >= id_count()) ids.resize(id + 1, -1);
        ids[id] = v;
        entries.push_back({v, id, len});
        max_length = std::max(max_length, len);
        ++count_ref(v);
        if constexpr (Store) {
            lists.resize(size());
            lists[v].push_back(id);
        }
    }

    void prepare_trie() const {
        assert(built);
        if (!depths.empty()) return;
        parents.resize(size(), -1);
        depths.resize(size(), -1);
        depths[0] = 0;
        // 補完済みの遷移先は現在の深さ以下。BFS で初めて見る先だけが子になる。
        for (int v : order) edges.neighbors(v, [&](int u) {
            if (depths[u] == -1) {
                depths[u] = depths[v] + 1;
                parents[u] = v;
            }
        });
    }

    void prepare_euler() const {
        assert(built);
        if (!in.empty()) return;
        in.resize(size());
        out.assign(size(), 1);
        for (int i = size() - 1; i > 0; --i) out[fail[order[i]]] += out[order[i]];
        // out は未処理なら部分木サイズ、処理後は次の子の区間の始端。
        out[0] = 1;
        for (int v : order) if (v) {
            int& cursor = out[fail[v]];
            in[v] = cursor;
            cursor += out[v];
            out[v] = in[v] + 1;
        }
    }

    template<class F>
    void visit(int v, F f) const {
        for (int u = v; u != -1; u = output[u])
            for (int j = first[u]; j != -1; j = next_entry[j]) f(entries[j]);
    }

    // 各位置での一致は直前 max_length 文字だけで決まる。長い本文では区間を
    // 少し重ね、独立な遷移を交互に進める。順序に依存しない集計専用。
    template<class S, class F>
    void tally(const S& s, F f) const {
        assert(built);
        f(0);
        if constexpr (Edges::dense && is_offset<Mapper> && std::is_convertible_v<const S&, std::string_view>) {
            const std::string_view text(s);
            const std::size_t n = text.size();
            if (n >= 1024 && std::size_t(max_length) <= n / 32) {
                constexpr int lanes = 8;
                const std::size_t width = n / lanes;
                int state[lanes]{};
                for (int j = 1; j < lanes; ++j)
                    for (std::size_t i = j * width - max_length; i < j * width; ++i)
                        state[j] = step(state[j], text[i]);
                for (std::size_t i = 0; i < width; ++i) {
                    for (int j = 0; j < lanes; ++j) {
                        state[j] = step(state[j], text[j * width + i]);
                        f(state[j]);
                    }
                }
                int v = state[lanes - 1];
                for (std::size_t i = lanes * width; i < n; ++i) {
                    v = step(v, text[i]);
                    f(v);
                }
                return;
            }
        }
        int v = 0;
        for (auto x : sequence(s)) {
            v = step(v, x);
            f(v);
        }
    }

    template<class S, class F>
    void scan(const S& s, F f) const {
        assert(built);
        int v = 0, r = 0;
        if (!f(v, r)) return;
        for (auto x : sequence(s)) {
            if (r == INT_MAX) throw std::length_error("AhoCorasick text");
            v = step(v, x);
            if (!f(v, ++r)) return;
        }
    }

public:
    struct Match { int l, r, id; };

    Automaton(int m = 0, Mapper mapper = Mapper()) : encode(std::move(mapper)) {
        if (m < 0) throw std::invalid_argument("AhoCorasick ID count");
        ids.assign(m, -1);
        entries.reserve(m);
        if constexpr (Store) lists.resize(1);
    }
    template<class S>
    explicit Automaton(const std::vector<S>& patterns, Mapper mapper = Mapper())
        : Automaton(0, std::move(mapper)) {
        ids.reserve(patterns.size());
        entries.reserve(patterns.size());
        for (const auto& s : patterns) add(s);
        build();
    }
    void reserve_nodes(int n) {
        assert(n >= 0);
        edges.reserve(n);
        if constexpr (Store) lists.reserve(n);
    }
    int size() const { return int(edges.rows.size()); }
    int id_count() const { return int(ids.size()); }
    int getID(int idx) const { return ids[idx]; }

    void add(const std::string& s, int idx) { insert(s, idx); }
    template<class S>
    void add(const S& s, int idx) { insert(s, idx); }
    template<class S>
    int add(const S& s) {
        while (unused < id_count() && ids[unused] >= 0) ++unused;
        insert(s, unused);
        return unused++;
    }
    void read() {
        assert(!built);
        std::string s;
        for (int i = 0; i < id_count(); ++i) {
            if (!contest_io_detail::read_fast(std::cin, s)) std::cin >> s;
            add(s, i);
        }
        build();
    }
    void build() {
        assert(!built);
        if constexpr (!Edges::dense) edges.prepare();
        fail.resize(size());
        order.reserve(size());
        order.push_back(0);
        for (int i = 0; i < size(); ++i) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(MKREEM_AHO_PORTABLE)
            // 大きな Trie の BFS は挿入順から離れるので、キュー内の少し先を読む。
            if constexpr (sizeof(typename Edges::Row) <= 128) {
                if (i + 24U < order.size()) {
                    const int u = order[i + 24U];
                    __builtin_prefetch(&edges.rows[u], 1, 1);
                    __builtin_prefetch(&fail[u], 0, 1);
                }
            }
#endif
            const int v = order[i], f = fail[v];
            if (v) {
                count_ref(v) += get_cnt(f);
                if constexpr (Store) {
                    if (!lists[f].empty())
                        lists[v].insert(lists[v].end(), lists[f].begin(), lists[f].end());
                }
            }
            edges.complete(v, fail, order);
        }
        if constexpr (Edges::dense) edges.only.clear();
        built = true;
    }

    // to は変換済みの文字番号を受け取る。構築前は Trie の辺（存在しなければ -1）。
    int to(int pos, Symbol i) const {
        assert(Edges::valid(i));
        if constexpr (Edges::dense) return edges.edge(pos, i);
        else return built ? edges.go(pos, i, fail) : edges.edge(pos, i);
    }
    template<class T>
    int step(int v, T x) const {
        assert(built);
        return edges.go(v, encode(x), fail);
    }
    template<class S>
    int move(int v, const S& s) const {
        for (auto x : sequence(s)) v = step(v, x);
        return v;
    }
    int failure_link(int v) const { return built ? fail[v] : 0; }
    int get_cnt(int v) const { return edges.rows[v].count; }
    int terminal_count(int v) const {
        return get_cnt(v) - (built && v ? get_cnt(fail[v]) : 0);
    }
    bool is_accept(int v) const { return terminal_count(v) != 0; }
    bool has_match(int v) const { return get_cnt(v) != 0; }
    const std::vector<int>& get_idxes(int pos) const {
        if constexpr (Store) return lists[pos];
        static const std::vector<int> empty;
        return empty;
    }

    const std::vector<int>& bfs_order() const { assert(built); return order; }
    std::vector<int> reverse_bfs_order() const {
        assert(built);
        return {order.rbegin(), order.rend()};
    }
    int parent(int v) const { prepare_trie(); return parents[v]; }
    int depth(int v) const { prepare_trie(); return depths[v]; }
    std::vector<std::vector<int>> failure_tree() const {
        assert(built);
        std::vector<std::vector<int>> tree(size());
        for (int v : order) if (v) tree[fail[v]].push_back(v);
        return tree;
    }
    std::pair<int, int> subtree_range(int v) const {
        prepare_euler();
        return {in[v], out[v]};
    }

    // 終端に直接登録された ID のみを登録順に結ぶ。根の先は -1。
    void prepare_matches() const {
        assert(built);
        if (!output.empty()) return;
        first.assign(size(), -1);
        next_entry.resize(entries.size());
        for (int j = int(entries.size()) - 1; j >= 0; --j) {
            const int v = entries[j].state;
            next_entry[j] = first[v];
            first[v] = j;
        }
        output.assign(size(), -1);
        for (int v : order) if (v) {
            const int f = fail[v];
            output[v] = first[f] >= 0 ? f : output[f];
        }
    }
    int output_link(int v) const { prepare_matches(); return output[v]; }
    std::vector<int> match_ids(int v) const {
        prepare_matches();
        std::vector<int> result;
        result.reserve(get_cnt(v));
        visit(v, [&](const Registration& a) { result.push_back(a.id); });
        return result;
    }

    template<class S>
    bool contains(const S& s) const {
        assert(built);
        int v = 0;
        if (has_match(v)) return true;
        for (auto x : sequence(s)) {
            v = step(v, x);
            if (has_match(v)) return true;
        }
        return false;
    }
    template<class S>
    long long count(const S& s) const {
        long long sum = 0;
        tally(s, [&](int v) { sum += get_cnt(v); });
        return sum;
    }
    template<class S>
    std::vector<long long> count_each(const S& s) const {
        std::vector<long long> hits(size()), result(id_count());
        tally(s, [&](int v) { ++hits[v]; });
        for (int i = size() - 1; i > 0; --i) hits[fail[order[i]]] += hits[order[i]];
        for (auto a : entries) result[a.id] += hits[a.state];
        return result;
    }
    template<class S>
    int count_distinct(const S& s) const {
        std::vector<unsigned char> seen(size()), found(id_count());
        tally(s, [&](int v) { seen[v] = 1; });
        for (int i = size() - 1; i > 0; --i) seen[fail[order[i]]] |= seen[order[i]];
        int n = 0;
        for (auto a : entries) if (seen[a.state] && !found[a.id]) {
            found[a.id] = 1;
            ++n;
        }
        return n;
    }

    // 終点昇順、同じ終点では長い順、同じ文字列は登録順。
    template<class S, class F>
    void for_each_match(const S& s, F&& f) const {
        prepare_matches();
        scan(s, [&](int v, int r) {
            if (has_match(v)) visit(v, [&](const Registration& a) {
                f(Match{r - a.length, r, a.id});
            });
            return true;
        });
    }
    template<class S>
    std::vector<Match> find_all(const S& s) const {
        std::vector<Match> result;
        for_each_match(s, [&](Match m) { result.push_back(m); });
        return result;
    }
    template<class S>
    std::optional<Match> find_first(const S& s) const {
        prepare_matches();
        std::optional<Match> result;
        scan(s, [&](int v, int r) {
            if (!has_match(v)) return true;
            const auto& a = entries[first[first[v] != -1 ? v : output[v]]];
            result = Match{r - a.length, r, a.id};
            return false;
        });
        return result;
    }

private:
    template<class T, class Value, class Op>
    std::vector<T> fold(Value value, Op op, T e) const {
        assert(built);
        std::vector<T> result(size(), e);
        for (auto a : entries) result[a.state] = op(result[a.state], value(a));
        for (int v : order) if (v) result[v] = op(result[v], result[fail[v]]);
        return result;
    }
public:
    // 非可換でも可。各頂点の登録順、次に failure link 側の順に畳み込む。
    template<class T, class Op>
    std::vector<T> aggregate(const std::vector<T>& weights, Op op, T e) const {
        assert(weights.size() == ids.size());
        return fold([&](Registration a) -> decltype(auto) { return weights[a.id]; }, op, e);
    }
    std::vector<bool> forbidden_states() const {
        assert(built);
        std::vector<bool> bad(size());
        for (int v = 0; v < size(); ++v) bad[v] = has_match(v);
        return bad;
    }
    std::vector<int> longest_match() const {
        return fold([](Registration a) { return a.length; },
                    [](int x, int y) { return std::max(x, y); }, -1);
    }
    std::vector<int> shortest_match() const {
        auto d = fold([](Registration a) { return a.length; },
                      [](int x, int y) { return std::min(x, y); }, INT_MAX);
        for (int& x : d) if (x == INT_MAX) x = -1;
        return d;
    }
    std::vector<std::uint64_t> match_masks() const {
        if (id_count() > 64) throw std::length_error("AhoCorasick match mask");
        return fold([](Registration a) { return std::uint64_t(1) << a.id; },
                    [](std::uint64_t x, std::uint64_t y) { return x | y; }, std::uint64_t(0));
    }
};
} // namespace aho_corasick_detail

template<int siz, int base, bool store_matches = false,
         class Mapper = aho_corasick_detail::Offset<siz, base>>
struct AhoCorasick : aho_corasick_detail::Automaton<aho_corasick_detail::Dense<siz>, store_matches, Mapper> {
    using Base = aho_corasick_detail::Automaton<aho_corasick_detail::Dense<siz>, store_matches, Mapper>;
    using Base::Base;

    struct Links {
        std::vector<int> parent, fail, terminal;
    };

    // 走査用の完全遷移表を必要としないとき、登録順の頂点番号のまま計算する。
    template<class S>
    static Links build_links(const std::vector<S>& patterns, Mapper mapper = Mapper()) {
        using namespace aho_corasick_detail;
        if (patterns.size() > INT_MAX) throw std::length_error("AhoCorasick patterns");
        std::size_t bound = 1;
        for (const auto& s : patterns) {
            auto n = sequence(s).size();
            if (n > INT_MAX - bound) { bound = 1; break; }
            bound += n;
        }
        Branches<siz> trie;
        Links result;
        using Code = std::conditional_t<(siz <= 256), unsigned char, int>;
        std::vector<Code> letter;
        trie.nodes.reserve(bound);
        letter.reserve(bound);
        letter.push_back(0);
        result.parent.reserve(bound);
        result.parent.push_back(-1);
        result.terminal.reserve(patterns.size());
        for (const auto& s : patterns) {
            int v = 0;
            bool fresh = false;
            for (auto x : sequence(s)) {
                const int c = mapper(x);
                if (unsigned(c) >= unsigned(siz)) throw std::out_of_range("AhoCorasick symbol");
                if (!fresh) {
                    const int u = trie.insert(v, c);
                    if (u < int(letter.size())) {
                        v = u;
                        continue;
                    }
                    fresh = true;
                } else {
                    // 新しい辺の先は全て未登録。探索なしで 1 本の鎖を伸ばす。
                    if (letter.size() == INT_MAX) throw std::length_error("AhoCorasick states");
                    trie.nodes.back() = {c, int(letter.size())};
                    trie.nodes.emplace_back();
                }
                result.parent.push_back(v);
                v = int(letter.size());
                letter.push_back(Code(c));
            }
            result.terminal.push_back(v);
        }

        // 遷移に必要な失敗リンクだけを先に解決する。未確定なら (頂点, 再開位置)
        // を退避。依存先は真に浅いので循環しない。長い 1 本鎖でも再帰は不要。
        auto& fail = result.fail;
        fail.assign(letter.size(), -1);
        fail[0] = 0;
        std::vector<std::pair<int, int>> pending;
        for (int i = 1; i < int(letter.size()); ++i) {
            if (fail[i] >= 0) continue;
            int v = i, p = result.parent[i];
            for (;;) {
                int u = 0;
                while (p) {
                    if (fail[p] < 0) {
                        pending.emplace_back(v, p);
                        v = p;
                        p = result.parent[v];
                        continue;
                    }
                    p = fail[p];
                    u = trie.lookup(p, letter[v]);
                    if (u) break;
                }
                fail[v] = u;
                if (pending.empty()) break;
                v = pending.back().first;
                p = pending.back().second;
                pending.pop_back();
            }
        }
        return result;
    }

    // 登録した全てのパターンを部分文字列に持つ長さ length の文字番号列を数える。
    // 必要なパターンが少ない場合用。空文字列、重複、他の登録に含まれるものを省く。
    template<int Mod = 998244353>
    int count_containing_all(int length) const {
        static_assert(Mod > 0);
        if (length < 0) throw std::invalid_argument("AhoCorasick length");
        using U = std::uint64_t;
        const auto& bfs = this->bfs_order();
        std::vector<int> words;
        std::vector<bool> contained(this->size());
        // 末尾を削る操作と接尾辞への移動を組み合わせると、全ての部分文字列を拾える。
        for (int i = this->size() - 1; i > 0; --i) {
            const int v = bfs[i];
            if (!contained[v] && !this->is_accept(v)) continue;
            if (!contained[v]) words.push_back(v);
            contained[this->parent(v)] = contained[this->failure_link(v)] = true;
        }
        const int k = int(words.size());
        if (k >= 64) throw std::length_error("AhoCorasick essential patterns");
        if (Mod == 1 || k > length) return 0;
        const int longest = k ? this->depth(words[0]) : 0;
        if (longest > length) return 0;
        if (longest && longest == length) return k == 1;
        auto power = [length](U a) {
            U r = 1;
            for (int e = length; e; e >>= 1) {
                if (e & 1) r = r * a % Mod;
                a = a * a % Mod;
            }
            return r;
        };
        if (longest <= 1) {
            // 1 文字のパターンだけなら、禁止する文字数が等しい部分集合はまとめられる。
            std::array<U, 64> choose{};
            choose[0] = 1;
            for (int i = 1; i <= k; ++i)
                for (int j = i; j > 0; --j) choose[j] += choose[j - 1];
            U ans = 0;
            for (int i = 0; i <= k; ++i) {
                U x = choose[i] % Mod * power(siz - i) % Mod;
                ans += (i & 1) ? Mod - x : x;
            }
            return int(ans % Mod);
        }

        // suffix[v] の j ビットは、v が j 番目のパターンの真の接尾辞なら 1。
        std::vector<U> suffix(this->size());
        for (int j = 0; j < k; ++j)
            for (int v = this->failure_link(words[j]); v; v = this->failure_link(v))
                suffix[v] |= U(1) << j;

        // 1 行に「禁止語なし」と「末尾の各禁止語で初違反」を並べた巡回バッファ。
        const std::size_t stride = k + 1;
        const std::size_t rows = std::size_t(longest) + 1;
        if (rows > std::vector<unsigned>().max_size() / stride)
            throw std::length_error("AhoCorasick DP");
        struct Pattern {
            std::size_t offset;
            std::vector<std::size_t> overlap;
        };
        std::vector<Pattern> patterns(k);
        long long minimum = 0;
        for (int i = 0; i < k; ++i) {
            const int n = this->depth(words[i]);
            int need = n;
            patterns[i].offset = n * stride;
            for (int v = this->parent(words[i]); v; v = this->parent(v)) {
                if (!suffix[v]) continue;
                const int extra = n - this->depth(v);
                if (suffix[v] & ~(U(1) << i)) need = std::min(need, extra);
                const auto back = extra * stride;
                for (int j = 0; j < k; ++j) if ((suffix[v] >> j) & 1)
                    patterns[i].overlap.push_back(back - (j + 1));
            }
            // 極大な語の出現を終点順に選ぶと、各語は少なくとも need 文字を追加する。
            minimum += need;
        }
        if (minimum > length) return 0;

        std::vector<unsigned> dp(rows * stride);
        U ans = power(siz);
        for (U mask = 1; mask < (U(1) << k); ++mask) {
            std::array<int, 64> active;
            int cnt = 0;
            for (int i = 0; i < k; ++i) if ((mask >> i) & 1) active[cnt++] = i;
            std::fill(dp.begin(), dp.end(), 0);
            dp[0] = 1;
            std::size_t pos = 0;
            auto read_back = [&](std::size_t d) {
                return dp[pos >= d ? pos - d : pos - d + dp.size()];
            };
            for (int t = 0; t < length; ++t) {
                // 各減数は Mod 未満。最後の 1 回だけ剰余を取ればよい。
                U ways = U(siz) * dp[pos] + U(Mod) * cnt;
                pos += stride;
                if (pos == dp.size()) pos = 0;
                for (int a = 0; a < cnt; ++a) {
                    const int i = active[a];
                    // 正しい列の末尾に i を追加し、その途中で初違反した分を引く。
                    unsigned x = read_back(patterns[i].offset);
                    for (auto d : patterns[i].overlap) {
                        x -= read_back(d);
                        if (x >= Mod) x += Mod;
                    }
                    dp[pos + i + 1] = x;
                    ways -= x;
                }
                dp[pos] = unsigned(ways % Mod);
            }
            ans += (cnt & 1) ? Mod - dp[pos] : dp[pos];
            if (ans >= Mod) ans -= Mod;
        }
        return int(ans);
    }

    struct SafeTransitions {
        std::vector<int> states, index;
        std::vector<std::array<int, siz>> next;
    };

    // 禁止状態を除いて 0 から振り直す。禁止状態への遷移は -1。
    SafeTransitions safe_transitions() const {
        SafeTransitions t;
        const auto bad = this->forbidden_states();
        t.index.assign(this->size(), -1);
        for (int v = 0; v < this->size(); ++v) if (!bad[v]) {
            t.index[v] = int(t.states.size());
            t.states.push_back(v);
        }
        t.next.resize(t.states.size());
        for (int v : t.states)
            for (int i = 0; i < siz; ++i)
                t.next[t.index[v]][i] = t.index[this->to(v, i)];
        return t;
    }

    // 行が遷移元、列が遷移先。Matrix のコンストラクタに直接渡せる。
    template<class T = long long>
    std::vector<std::vector<T>> transition_matrix(bool avoid = true) const {
        const auto t = avoid ? safe_transitions() : SafeTransitions{};
        int n = avoid ? int(t.states.size()) : this->size();
        std::vector<std::vector<T>> a(n, std::vector<T>(n, T(0)));
        for (int v = 0; v < n; ++v) {
            for (int i = 0; i < siz; ++i) {
                int u = avoid ? t.next[v][i] : this->to(v, i);
                if (u >= 0) a[v][u] += T(1);
            }
        }
        return a;
    }
};

#endif // AhoCorasick_HPP
