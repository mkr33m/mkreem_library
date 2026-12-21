#include "../String/AhoCorasick.hpp"
#include "../String/DynamicAhoCorasick.hpp"
#include "../String/SparseAhoCorasick.hpp"
#include "../String/WeightedAhoCorasick.hpp"

#include <cstdlib>
#include <functional>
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
}
} // namespace

int main() {
    boundaries();
    random_dictionaries();
    updates();
    deep_chain();
}
