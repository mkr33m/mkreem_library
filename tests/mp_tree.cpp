#include "String/BorderTree.hpp"
#include "String/KMPAutomaton.hpp"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

static void check_tree(const std::string& s) {
    const int n = int(s.size());
    BorderTree t(s);
    assert(t.size() == n + 1);
    assert(t.parent(0) == -1 && t.depth(0) == 0);
    auto tree = t.failure_tree();
    assert(int(tree.size()) == n + 1);
    std::vector<int> seen(n + 1), pos(n + 1);
    std::vector<std::vector<int>> ok(n + 1, std::vector<int>(n + 1));
    for (int i = 0; i <= n; ++i) {
        for (int j : tree[i]) {
            assert(i < j && j <= n && t.parent(j) == i);
            ++seen[j];
        }
        const auto [l, r] = t.subtree_range(i);
        assert(0 <= l && l < r && r <= n + 1 && !pos[l]++);
        std::vector<int> borders;
        for (int k = i; k >= 0; --k) {
            ok[i][k] = (s.compare(0, k, s, i - k, k) == 0);
            if (ok[i][k] && k && k < i) borders.push_back(k);
        }
        const int count = int(borders.size());
        assert(t.border_count(i) == count);
        assert(t.depth(i) == count + (i != 0));
        if (i) assert(seen[i] == 1 && t.parent(i) == (count ? borders[0] : 0));
        for (int k = 0; k < count; ++k) assert(t.kth_border(i, k) == borders[k]);
        assert(!t.kth_border(i, -1) && !t.kth_border(i, count) && !t.kth_border(i, INT_MAX));
        assert(!t.max_border_leq(i, INT_MIN) && !t.min_border_geq(i, INT_MAX));
        assert(t.max_border_leq(i, INT_MAX) == (count ? borders.front() : 0));
        assert(t.min_border_geq(i, INT_MIN) == (count ? borders.back() : 0));
        for (int x = -1; x <= n + 1; ++x) {
            int low = 0, high = 0;
            for (int k : borders) {
                if (k <= x) low = std::max(low, k);
                if (k >= x) high = k;
            }
            assert(t.is_border(i, x) == (0 < x && x < i && ok[i][x]));
            assert(t.max_border_leq(i, x) == low);
            assert(t.min_border_geq(i, x) == high);
        }
    }
    for (int i = 0; i <= n; ++i) for (int j = 0; j <= n; ++j) {
        const auto [l, r] = t.subtree_range(i);
        int p = t.subtree_range(j).first;
        assert((l <= p && p < r) == ok[j][i]);
        int lca = 0, common = 0, count = 0;
        for (int k = 1; k <= std::min(i, j); ++k) {
            if (!ok[i][k] || !ok[j][k]) continue;
            lca = k;
            if (k < i && k < j) {
                common = k;
                ++count;
            }
        }
        assert(t.lca(i, j) == lca);
        assert(t.common_border(i, j) == common && t.common_border_count(i, j) == count);
    }
}

static void check_automaton(std::string_view s) {
    const int n = int(s.size());
    KMPAutomaton<3, 'a'> aut(s);
    assert(aut.size() == n + 1);
    auto safe = aut.transition_matrix();
    auto all = aut.transition_matrix<int>(false);
    assert(int(safe.size()) == n && int(all.size()) == n + 1);
    for (int i = 0; i <= n; ++i) {
        assert(aut.is_accept(i) == (i == n) && aut.step(i, '?') == 0);
        std::vector<int> row(n + 1);
        for (int c = 0; c < 3; ++c) {
            std::string p(s.substr(0, i));
            p.push_back(char('a' + c));
            int k = std::min(n, i + 1);
            while (s.substr(0, k) != std::string_view(p).substr(i + 1 - k)) --k;
            assert(aut.to(i, c) == k && aut.step(i, p.back()) == k);
            ++row[k];
        }
        assert(all[i] == row);
        if (i < n) {
            assert(int(safe[i].size()) == n);
            for (int j = 0; j < n; ++j) assert(safe[i][j] == row[j]);
        }
    }
}

int main() {
    for (int n = 0; n <= 9; ++n) for (int mask = 0; mask < (1 << n); ++mask) {
        std::string s(n, 'a');
        for (int i = 0; i < n; ++i) if (mask >> i & 1) s[i] = 'b';
        check_tree(s);
        check_automaton(s);
    }
    std::mt19937 rng(20261223);
    for (int t = 0; t < 200; ++t) {
        std::string s(rng() % 48, 'a');
        for (char& c : s) c = char('a' + rng() % 3);
        check_tree(s);
        check_automaton(s);
    }
    check_tree("abacabadabacabaeabacabadabacaba");
    assert(BorderTree("ababa").common_border(3, 5) == 1);
    const std::vector<int> p{-2, 0, -2};
    assert(BorderTree(p).is_border(3, 1));
    KMPAutomaton<3, -2> seq(p);
    assert(seq.step(0, UINT64_MAX) == 0 && seq.step(0, INT64_MIN) == 0);
    assert(seq.step(0, -2) == 1 && seq.step(1, 0U) == 2 && seq.step(2, -2) == 3);
    KMPAutomaton<2, 'a'> aut("aba");
    int v = 0, matches = 0;
    for (char c : std::string("ababa")) {
        v = aut.step(v, c);
        matches += aut.is_accept(v);
    }
    assert(matches == 2);
    KMPAutomaton<256> bytes(std::string("\xff\0", 2));
    assert(bytes.step(0, char(255)) == 1 && bytes.step(1, 0) == 2);
    try {
        KMPAutomaton<2, 'a'> invalid("ac");
        assert(false);
    } catch (const std::out_of_range&) {}
    const int n = 500000;
    BorderTree chain(std::string(n, 'x'));
    assert(chain.kth_border(n, n - 2) == 1 && chain.border_count(n) == n - 1);
    assert(chain.common_border(n, n - 1) == n - 2);
    assert(chain.max_border_leq(n, 10000) == 10000 && chain.min_border_geq(n, 9999) == 9999);
}
