#include "../String/AhoCorasick.hpp"
#include "../String/DynamicAhoCorasick.hpp"
#include "../String/SparseAhoCorasick.hpp"
#include "../String/WeightedAhoCorasick.hpp"

#include <cstdlib>
#include <forward_list>
#include <functional>
#include <limits>
#include <map>
#include <random>
#include <tuple>

namespace {
void check(bool ok) {
    if (!ok) std::abort();
}

std::mt19937 rng(712081);
int pick(int n) { return int(rng() % n); }
std::string gen(int n) {
    std::string s(pick(n + 1), 'a');
    for (char& c : s) c += pick(3);
    return s;
}

using Strings = std::vector<std::string>;
using Hit = std::tuple<int, int, int>;

std::vector<Hit> naive(const Strings& p, const std::string& s) {
    std::vector<Hit> result;
    for (int r = 0; r <= int(s.size()); ++r) {
        std::vector<Hit> at;
        for (int i = 0; i < int(p.size()); ++i) {
            int l = r - int(p[i].size());
            if (l >= 0 && s.compare(l, r - l, p[i]) == 0) at.emplace_back(l, r, i);
        }
        std::sort(at.begin(), at.end());
        result.insert(result.end(), at.begin(), at.end());
    }
    return result;
}

template<class AC>
void verify(const AC& ac, const Strings& p, const std::string& s, bool store) {
    auto hits = naive(p, s);
    std::vector<long long> freq(p.size());
    int distinct = 0;
    for (auto [l, r, i] : hits) distinct += ++freq[i] == 1;
    check(ac.count_each(s) == freq && ac.count_distinct(s) == distinct);
    check(ac.count(std::string_view(s)) == (long long)hits.size());
    check(ac.contains(s) == !hits.empty());
    auto first = ac.find_first(s);
    check(bool(first) == !hits.empty());
    if (first) check(Hit(first->l, first->r, first->id) == hits.front());
    auto all_hits = ac.find_all(s);
    check(all_hits.size() == hits.size());
    int j = 0;
    ac.for_each_match(s, [&](auto h) {
        auto a = all_hits[j];
        check(Hit(h.l, h.r, h.id) == hits[j] && Hit(a.l, a.r, a.id) == hits[j]);
        ++j;
    });
    check(j == int(hits.size()));

    std::vector<std::string> label(ac.size()), tags;
    for (int i = 0; i < int(p.size()); ++i) {
        tags.push_back(std::to_string(i) + ",");
        int v = 0;
        std::string path;
        for (char c : p[i]) {
            path += c;
            v = ac.step(v, c);
            label[v] = path;
        }
        check(ac.getID(i) == v && ac.move(0, p[i]) == v);
    }
    auto ordered = ac.aggregate(tags, std::plus<std::string>(), std::string());
    auto masks = ac.match_masks();
    auto lo = ac.shortest_match(), hi = ac.longest_match();
    auto bad = ac.forbidden_states();
    auto ft = ac.failure_tree();
    auto b = ac.bfs_order();
    auto rev = ac.reverse_bfs_order();
    check(int(b.size()) == ac.size() && b[0] == 0 && std::equal(b.begin(), b.end(), rev.rbegin()));
    std::vector<int> starts(ac.size());
    for (int i = 0; i < ac.size(); ++i) {
        int v = b[i];
        if (i) check(ac.depth(v) >= ac.depth(b[i - 1]));
        check(ac.depth(v) == int(label[v].size()));
        if (!v) check(ac.parent(v) == -1 && ac.failure_link(v) == 0);
        else {
            check(label[ac.parent(v)] + label[v].back() == label[v]);
            int f = 0;
            for (int k = 1; k < ac.depth(v); ++k) {
                auto it = std::find(label.begin(), label.end(), label[v].substr(k));
                if (it != label.end()) {
                    f = int(it - label.begin());
                    break;
                }
            }
            check(ac.failure_link(v) == f);
            check(std::count(ft[f].begin(), ft[f].end(), v) == 1);
        }
        auto [l, r] = ac.subtree_range(v);
        check(0 <= l && l < r && r <= ac.size() && ++starts[l] == 1);
        for (int u = 0; u < ac.size(); ++u) {
            int x = ac.subtree_range(u).first;
            bool suffix = ac.depth(u) >= ac.depth(v)
                       && label[u].substr(ac.depth(u) - ac.depth(v)) == label[v];
            check(suffix == (l <= x && x < r));
        }
        std::vector<int> ids;
        std::string joined;
        std::uint64_t mask = 0;
        int count = 0, longest = -1, shortest = -1, output = -1;
        for (auto [a, z, id] : naive(p, label[v])) if (z == ac.depth(v)) {
            if (!a) ++count;
            else if (output == -1) output = ac.getID(id);
            if (longest < 0) longest = z - a;
            shortest = z - a;
            mask |= std::uint64_t(1) << id;
            ids.push_back(id);
            joined += tags[id];
        }
        check(ac.get_cnt(v) == int(ids.size()) && ac.terminal_count(v) == count);
        check(ac.is_accept(v) == (count > 0) && ac.has_match(v) == !ids.empty());
        check(ac.output_link(v) == output && ac.match_ids(v) == ids);
        check(store ? ac.get_idxes(v) == ids : ac.get_idxes(v).empty());
        check(masks[v] == mask && bad[v] == !ids.empty());
        check(ordered[v] == joined && lo[v] == shortest && hi[v] == longest);
    }
}

void random_dictionaries() {
    for (int it = 0; it < 1200; ++it) {
        Strings p(pick(10));
        for (auto& s : p) s = gen(6);
        std::string s = gen(28);
        AhoCorasick<3, 'a'> ac(p);
        verify(ac, p, s, false);
        verify(AhoCorasick<3, 'a', true>(p), p, s, true);
        verify(SparseAhoCorasick<>(p), p, s, false);
        auto t = ac.safe_transitions();
        auto a = ac.transition_matrix();
        auto full = ac.transition_matrix<int>(false);
        check(a.size() == t.states.size());
        for (int v = 0; v < ac.size(); ++v) {
            int x = t.index[v];
            check((x == -1) == ac.has_match(v));
            if (x != -1) check(t.states[x] == v);
            for (int c = 0; c < 3; ++c) {
                int u = ac.to(v, c);
                --full[v][u];
                if (x != -1) {
                    int y = t.index[u];
                    check(y == t.next[x][c]);
                    if (y != -1) --a[x][y];
                }
            }
        }
        for (const auto& row : a) for (auto x : row) check(x == 0);
        for (const auto& row : full) for (int x : row) check(x == 0);
    }
}

template<class T>
void weighted_extremes() {
    const T lo = std::numeric_limits<T>::min(), hi = std::numeric_limits<T>::max();
    WeightedAhoCorasick<2, 'a', T> dict;
    dict.add("a", lo);
    dict.add("a", hi);
    dict.build();
    check(dict.count("ba") == T(lo + hi));
    dict.disable(1);
    check(dict.count("ba") == lo);
    dict.set_weight(0, hi);
    check(dict.count("ab") == hi);
    dict.set_weight(0, lo);
    dict.enable(1);
    check(dict.count("a") == T(lo + hi));
}

void weighted_scans() {
    weighted_extremes<signed char>();
    weighted_extremes<long long>();
    weighted_extremes<unsigned long long>();
#ifdef __SIZEOF_INT128__
    weighted_extremes<__int128>();
#endif
    WeightedAhoCorasick<2, 'a'> dict;
    dict.add("", -2);
    dict.add("aa", 3);
    dict.add(std::string(64, 'a'), 4);
    for (int i = 0; i < dict.size(); ++i) dict.disable(i);
    dict.build();
    std::string text(192, 'a');
    text[100] = '!';
    const std::forward_list<char> list(text.begin(), text.end());
    check(dict.count(text) == 0);
    // 長さを取得できる列と、1 回だけ走査する列で同じ結果を返す。
    for (int i = 0; i < dict.size(); ++i) dict.enable(i);
    for (int x : {4, -7, 0}) {
        dict.set_weight(2, x);
        const int expected = -2 * 193 + 3 * 189 + x * 65;
        check(dict.count(text) == expected);
        check(dict.count(list) == expected);
        check(dict.count(std::vector<int>(text.begin(), text.end())) == expected);
    }
}

void updates() {
    for (int it = 0; it < 120; ++it) {
        DynamicAhoCorasick<3, 'a'> dyn;
        WeightedAhoCorasick<3, 'a'> dict;
        Strings p;
        std::vector<bool> live;
        std::vector<int> w;
        for (int i = 0; i < 70; ++i) {
            if (p.empty() || pick(2)) {
                p.push_back(gen(10));
                live.push_back(true);
                w.push_back(pick(17) - 8);
                check(dyn.add(p.back()) == int(p.size()) - 1);
                check(dict.add(p.back(), w.back()) == int(p.size()) - 1);
            } else {
                int j = pick(int(p.size()));
                check(dyn.erase(j) == live[j]);
                live[j] = false;
                dict.disable(j);
            }
            if (!pick(10)) dyn.compact();
            auto s = gen(30);
            int total = 0;
            for (auto h : naive(p, s)) total += live[std::get<2>(h)];
            check(dyn.count(s) == total && dyn.contains(s) == bool(total));
            check(dyn.size() == std::count(live.begin(), live.end(), true));
        }
        dict.build();
        for (int i = 0; i < 75; ++i) {
            int j = pick(int(p.size()));
            if (pick(2)) {
                live[j] = !live[j];
                dict.set_enabled(j, live[j]);
            } else if (pick(2)) {
                int x = pick(19) - 9;
                w[j] += x;
                dict.add_weight(j, x);
            } else {
                w[j] = pick(17) - 8;
                dict.set_weight(j, w[j]);
            }
            check(dict.weight(j) == w[j] && dict.is_enabled(j) == live[j]);
            auto s = gen(40);
            long long total = 0, last = 0;
            for (auto [l, r, id] : naive(p, s)) if (live[id]) {
                total += w[id];
                if (r == int(s.size())) last += w[id];
            }
            check(dict.count(s) == total);
            check(dict.score(dict.automaton().move(0, s)) == last);
        }
    }
}

void boundaries() {
    AhoCorasick<26, 'a', true> legacy(5);
    legacy.reserve_nodes(40);
    legacy.add(std::string("he"), 1);
    legacy.add("she", 1);
    legacy.add("he", 3);
    check(legacy.add("he") == 0 && legacy.add("") == 2);
    check(legacy.getID(4) == -1 && legacy.to(0, 0) == -1);
    int v = legacy.getID(1);
    check(legacy.failure_link(v) == 0 && legacy.get_cnt(v) == 1);
    check(legacy.get_idxes(v) == std::vector<int>{1});
    legacy.build();
    check(legacy.match_ids(v) == std::vector<int>({1, 1, 3, 0, 2}));
    check(legacy.get_idxes(v) == legacy.match_ids(v));
    check(legacy.count_each("she") == std::vector<long long>({1, 2, 4, 1, 0}));
    check(legacy.count_distinct("she") == 4 && legacy.count("she") == 8);
    check(legacy.aggregate(std::vector<int>{1,2,3,4,5}, std::plus<int>(), 0)[v] == 12);
    check(legacy.safe_transitions().states.empty());
    AhoCorasick<26, 'a'> ac(Strings{"he", "sher"});
    int u = ac.move(0, "she");
    check(!ac.is_accept(u) && ac.has_match(u) && ac.count("he#he") == 2);
    check(ac.find_first("she")->l == 1);
    bool invalid = false;
    try {
        AhoCorasick<2, 'a'> small;
        small.add("abc");
    } catch (const std::out_of_range&) { invalid = true; }
    check(invalid);

    std::string bytes{char(255), char(0), char(128)};
    AhoCorasick<256, 0> raw;
    raw.add(std::string_view(bytes));
    raw.build();
    check(raw.count(bytes + bytes) == 2 && raw.to(0, 255) == 1);
    std::vector<int> seq{-2, -1, 0, -2, -1};
    AhoCorasick<3, -2> negative;
    negative.add(std::vector<int>{-2, -1});
    negative.build();
    check(negative.count(seq) == 2);
    auto encode = [](char c) { return (c == 'B' || c == 'b') ? 1 : 0; };
    AhoCorasick<2, 0, false, decltype(encode)> custom(0, encode);
    custom.add("aB");
    custom.build();
    check(custom.count("Abab") == 2);

    using Seq = std::vector<long long>;
    AhoCorasickAlphabet<long long> alphabet({LLONG_MAX, LLONG_MIN, LLONG_MIN});
    check(alphabet.size() == 2);
    std::vector<Seq> p{{LLONG_MAX, LLONG_MIN}, {LLONG_MIN}};
    AhoCorasick<2, 0, false, decltype(alphabet)> compressed(p, alphabet);
    SparseAhoCorasick<> sparse(p);
    Seq text{LLONG_MAX, LLONG_MIN, 17, LLONG_MIN};
    check(sparse.count_each(text) == std::vector<long long>({1, 2}));
    check(compressed.count_each(text) == sparse.count_each(text));
    AhoCorasick<2, 0> high(64);
    high.add(Seq{0}, 63);
    high.build();
    check(high.match_masks()[1] == (std::uint64_t(1) << 63));
    check(high.count(Seq{LLONG_MAX, LLONG_MIN, 0}) == 1);
    WeightedAhoCorasick<2, 'a'> weighted;
    weighted.add("a", LLONG_MIN);
    weighted.build();
    check(weighted.count("a") == LLONG_MIN);
    weighted.set_weight(0, LLONG_MAX);
    check(weighted.count("a") == LLONG_MAX);
    weighted.disable(0);
    check(weighted.count("a") == 0);
    check(!DynamicAhoCorasick<2, 'a'>().erase(-1));
}

void deep_chain() {
    constexpr int n = 100000;
    AhoCorasick<2, 'a'> ac;
    ac.reserve_nodes(n + 1);
    for (int i = 0; i < n; ++i) ac.add("a");
    std::string s(n, 'a');
    ac.add(s);
    ac.build();
    ac.prepare_matches();
    check(ac.count(s) == 1LL * n * n + 1);
    auto counts = ac.count_each(s);
    check(counts.front() == n && counts.back() == 1);
    check(ac.depth(n) == n && ac.output_link(n) == 1);
    check(ac.subtree_range(1) == std::make_pair(1, n + 1));
    check(ac.match_ids(n).size() == n + 1 && ac.find_first(s)->id == 0);

    // 先に登録した語から未確定の失敗リンクを n 個たどる。
    auto links = AhoCorasick<3, 'a'>::build_links(Strings{"b" + s + "c", s});
    check(links.fail[n + 1] == 2 * n + 2 && links.fail[n + 2] == 0);
    check(links.fail[2 * n + 2] == 2 * n + 1);
}

// 全ての文字を根ともう一つの頂点の子にして、文字種数の境界と高次数を調べる。
// 失敗リンクに依存せず、接頭辞の集合から最長一致する接尾辞を求める。
template<int Sigma>
void alphabet_edges() {
    using AC = AhoCorasick<Sigma, 0>;
    Strings p{""};
    for (int c = Sigma - 1; c >= 0; --c) {
        p.push_back(std::string{char(Sigma - 1), char(c)});
        p.push_back(std::string(1, char(c)));
    }
    std::string text;
    for (int i = 0; i < 80; ++i) {
        std::string s(1 + pick(7), 0);
        for (char& c : s) c = char(pick(Sigma));
        p.push_back(s);
        text += s;
    }
    for (int i = 0; i < 2048; ++i) text += char(pick(Sigma));

    AC ac;
    SparseAhoCorasick<> sparse;
    std::map<std::string, int> trie{{"", 0}};
    Strings labels{""};
    std::vector<int> ends;
    std::vector<long long> freq(64);
    long long sum = 0;
    for (int i = 0; i < int(p.size()); ++i) {
        std::string path;
        for (char c : p[i]) {
            path += c;
            if (trie.emplace(path, int(labels.size())).second) labels.push_back(path);
        }
        ends.push_back(trie.at(path));
        const int id = i % 64;
        ac.add(p[i], id);
        sparse.add(p[i], id);
        for (std::size_t j = 0; (j = text.find(p[i], j)) != std::string::npos; ++j) {
            ++freq[id];
            ++sum;
        }
    }
    ac.build();
    sparse.build();
    check(ac.count(text) == sum && sparse.count(text) == sum);
    check(ac.count_each(text) == freq && sparse.count_each(text) == freq);
    check(ac.size() == int(labels.size()) && ac.size() == sparse.size());
    auto suffix = [&](std::string s) {
        while (!trie.count(s)) s.erase(0, 1);
        return trie.at(s);
    };
    for (int v = 0; v < ac.size(); ++v) {
        int f = v ? suffix(labels[v].substr(1)) : 0;
        check(ac.failure_link(v) == f && sparse.failure_link(v) == f);
        for (int c = 0; c < Sigma; ++c) {
            int u = suffix(labels[v] + char(c));
            check(ac.to(v, c) == u && sparse.to(v, c) == u);
        }
    }
    auto links = AC::build_links(p);
    check(links.terminal == ends && links.parent.size() == labels.size());
    check(links.fail.size() == labels.size());
    for (int v = 0; v < ac.size(); ++v) {
        int parent = v ? trie.at(labels[v].substr(0, labels[v].size() - 1)) : -1;
        check(links.parent[v] == parent && links.fail[v] == ac.failure_link(v));
    }
}

void other_symbols() {
    using AC = AhoCorasick<3, -2>;
    auto empty = AC::build_links(std::vector<std::vector<int>>{});
    check(empty.terminal.empty() && empty.parent == std::vector<int>{-1});
    check(empty.fail == std::vector<int>{0});
    std::vector<std::vector<int>> p{{-2, -1, 0}, {}, {-1, 0}, {-2, -1, 0}};
    auto links = AC::build_links(p);
    check(links.terminal == std::vector<int>({3, 0, 5, 3}));
    check(links.fail == std::vector<int>({0, 0, 4, 5, 0, 0}));

    bool invalid = false;
    try { AC::build_links(std::vector<std::vector<int>>{{-2, -1, 1}}); }
    catch (const std::out_of_range&) { invalid = true; }
    check(invalid);

    // 整数キーが密集する区間、穴、両端の巨大な差を同じ Trie に混ぜる。
    SparseAhoCorasick<> numeric;
    for (long long x = -4; x <= 4; ++x) if (x) numeric.add(std::vector<long long>{x, x});
    for (long long x = -4; x <= 4; ++x) numeric.add(std::vector<long long>{1, x});
    numeric.add(std::vector<long long>{LLONG_MIN});
    numeric.add(std::vector<long long>{LLONG_MAX});
    int a = numeric.to(0, 1);
    check(numeric.to(a, -2) >= 0);
    numeric.build();
    check(numeric.to(a, -2) == numeric.getID(10));
    check(numeric.to(a, LLONG_MAX) == numeric.getID(18));
    check(numeric.count(std::vector<long long>{1, 1, LLONG_MIN, LLONG_MAX}) == 4);

    // 順序だけで同値性が決まるキー。既定構築、ハッシュ、operator== は不要。
    struct Key {
        int x;
        explicit Key(int value) : x(value) {}
        bool operator<(const Key& b) const { return x < b.x; }
    };
    SparseAhoCorasick<Key> sparse;
    sparse.add(std::vector<int>{8, 2});
    sparse.add(std::vector<int>{2});
    sparse.add(std::vector<int>{2, 8});
    sparse.build();
    check(sparse.count_each(std::vector<int>{8, 2, -1, 2, 8}) == std::vector<long long>({1, 2, 1}));
}

void containing_all() {
    using AC = AhoCorasick<3, 'a'>;
    for (int it = 0; it < 200; ++it) {
        int len = pick(8), words = 1;
        for (int j = 0; j < len; ++j) words *= 3;
        AC ac(10);
        Strings p(pick(7));
        for (auto& s : p) {
            s = gen(5);
            ac.add(s, pick(3)); // ID が重なっても各登録を満たす必要がある。
        }
        ac.build();
        int expected = 0;
        std::string text(len, 'a');
        for (int code = 0; code < words; ++code) {
            int x = code;
            for (char& c : text) {
                c = char('a' + x % 3);
                x /= 3;
            }
            bool ok = true;
            for (const auto& s : p) ok &= text.find(s) != std::string::npos;
            expected += ok;
        }
        check(ac.count_containing_all(len) == expected);
        check(ac.count_containing_all<10>(len) == expected % 10);
    }

    AC empty(Strings{"", ""});
    check(empty.count_containing_all(0) == 1 && empty.count_containing_all(3) == 27);
    check(empty.count_containing_all<1>(0) == 0);
    bool negative = false;
    try { empty.count_containing_all(-1); }
    catch (const std::invalid_argument&) { negative = true; }
    check(negative);

    AC repeated;
    for (int i = 1; i <= 80; ++i) repeated.add(std::string(i, 'a'));
    repeated.add("baaaaaaaaaa");
    repeated.add("baaaaaaaaaa");
    repeated.build();
    check(repeated.count_containing_all(80) == 0);
    check(repeated.count_containing_all(81) == 1);

    // 大きな法での遅延剰余。a と b が両方現れる列は 3^n - 2*2^n + 1 個。
    long long a = 1, b = 1;
    for (int i = 0; i < 2048; ++i) {
        a = a * 3 % INT_MAX;
        b = b * 2 % INT_MAX;
    }
    AC ab(Strings{"a", "b"});
    check(ab.count_containing_all<INT_MAX>(2048) == (a - 2 * b + 1 + 2LL * INT_MAX) % INT_MAX);

    // 周期的なパターン・相互の重なりを、出現済み集合を持つ普通の DP で検算する。
    AC overlap(Strings{"aaaa", "abaa", "aaab", "baba", "c"});
    const auto masks = overlap.match_masks();
    const int n = overlap.size();
    std::vector<unsigned> dp(32 * n);
    dp[0] = 1;
    for (int i = 1; i <= 100; ++i) {
        std::vector<unsigned> next(32 * n);
        for (int v = 0; v < n; ++v) for (int c = 0; c < 3; ++c) {
            const int u = overlap.to(v, c);
            for (int b = 0; b < 32; ++b) {
                auto& x = next[(b | masks[u]) * n + u];
                x = (x + dp[b * n + v]) % INT_MAX;
            }
        }
        dp.swap(next);
        if (i == 9 || i == 23 || i == 100) {
            unsigned total = 0;
            for (int v = 0; v < n; ++v) total = (total + dp[31 * n + v]) % INT_MAX;
            check(overlap.count_containing_all<INT_MAX>(i) == int(total));
        }
    }

    AC large;
    for (int i = 0; i < 64; ++i) {
        std::string s(4, 'a');
        int x = i;
        for (char& c : s) {
            c = char('a' + x % 3);
            x /= 3;
        }
        large.add(s);
    }
    large.build();
    bool too_many = false;
    try { large.count_containing_all(256); }
    catch (const std::length_error&) { too_many = true; }
    check(too_many);
}

void split_scan() {
    for (int n : {1023, 1024, 1025, 1054, 1055, 1056, 2051}) {
        for (int k : {n / 32, n / 32 + 1}) {
            std::string word(k, '\1');
            word[k - 2] = '\0';
            word.back() = '\2';
            Strings p{"", word, word.substr(1), word, std::string(1, '\0'), "\1\1"};
            AhoCorasick<4, 0> ac(p);
            std::string text(n, '\1');
            for (int j = 1; j < 8; ++j) {
                int cut = n * j / 8;
                text.replace(cut - k + 1, k, word);
                text[cut + 1] = '#';
                if (j % 3 == 0) text[cut - 3] = '#';
            }
            std::vector<long long> freq(p.size());
            long long total = 0;
            for (int i = 0; i < int(p.size()); ++i) {
                for (std::size_t j = 0; (j = text.find(p[i], j)) != std::string::npos; ++j) {
                    ++freq[i];
                    ++total;
                }
            }
            WeightedAhoCorasick<4, 0> weighted;
            for (int i = 0; i < int(p.size()); ++i) weighted.add(p[i], i - 3);
            weighted.build();
            long long expected = 0;
            for (int i = 0; i < int(p.size()); ++i) expected += freq[i] * (i - 3);
            check(weighted.count(text) == expected);
            weighted.disable(1);
            check(weighted.count(text) == expected + 2 * freq[1]);
            // 一括復元の対象外で、根を含む N+1 点の 32 点単位の端数を調べる。
            for (bool large : {false, true}) {
                WeightedAhoCorasick<4, 0> sparse;
                sparse.add("", -2);
                sparse.add("\1\1", 3);
                sparse.add("\1\1", -1);
                long long answer = -2 * freq[0] + 2 * freq.back();
                if (large) {
                    sparse.add(word, 7);
                    answer += 7 * freq[1];
                    for (int x = 0; x < 4096; ++x) {
                        std::string padding(6, '\0');
                        for (int j = 0; j < 6; ++j) padding[j] = char((x >> (2 * j)) & 3);
                        sparse.add(padding, 0);
                    }
                }
                sparse.build();
                check(large ? sparse.automaton().size() > 2 * n : sparse.automaton().size() < 32);
                check(sparse.count(text) == answer);
                sparse.disable(2);
                check(sparse.count(text) == answer + freq.back());
                check(sparse.count(std::vector<int>(text.begin(), text.end())) == answer + freq.back());
            }
            check(ac.count(text) == total && ac.count_each(text) == freq);
            check(ac.count(std::string_view(text)) == total);
            check(ac.count_distinct(text) == int(p.size()));
        }
    }
    AhoCorasick<4, 0> empty(Strings{"", ""});
    std::string zeros(1025, '\0');
    check(empty.count(zeros) == 2052);
    check(empty.count_each(zeros) == std::vector<long long>({1026, 1026}));
}
} // namespace

int main() {
    split_scan();
    boundaries();
    random_dictionaries();
    updates();
    weighted_scans();
    deep_chain();
    alphabet_edges<1>();
    alphabet_edges<2>();
    alphabet_edges<4>();
    alphabet_edges<26>();
    alphabet_edges<64>();
    alphabet_edges<256>();
    other_symbols();
    containing_all();
}
