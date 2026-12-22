#include "../String/SuffixArray.hpp"
#include <random>
#include <set>

void check_tree(const std::string& s) {
    const int n = int(s.size());
    SuffixArray index(s);
    using Key = std::tuple<int, int, int>;
    std::set<Key> intervals, expected;
    index.for_each_lcp_interval([&](int l, int r, int h) {
        assert(intervals.emplace(l, r, h).second);
    });
    for (int k = 0; k + 1 < n; ++k) {
        const int h = index.lcp_array[k];
        if (!h) continue;
        int l = k, r = k + 2;
        while (l && index.lcp_array[l - 1] >= h) --l;
        while (r < n && index.lcp_array[r - 1] >= h) ++r;
        expected.emplace(l, r, h);
    }
    assert(intervals == expected);
    auto nodes = index.suffix_tree();
    assert(nodes[0].parent == -1 && nodes[0].depth == 0 && nodes[0].l == 0 && nodes[0].r == n);
    std::vector<int> seen(n), children(nodes.size()), ends(nodes.size());
    for (int i = 0; i < int(nodes.size()); ++i) {
        auto [p, h, l, r, suffix] = nodes[i];
        if (i) {
            assert(0 <= p && p < i && h > nodes[p].depth);
            assert(nodes[p].l <= l && l < r && r <= nodes[p].r);
            assert(l == ends[p]);
            ends[p] = r;
            ++children[p];
            if (r > l + 1) assert(intervals.erase({l, r, h}));
        }
        ends[i] = l;
        if (suffix != -1) {
            assert(index[l] == suffix && n - suffix == h);
            assert(!seen[suffix]++);
            ++ends[i];
        }
    }
    for (int i = 0; i < int(nodes.size()); ++i) {
        assert(ends[i] == nodes[i].r);
        if (i && nodes[i].suffix == -1) assert(children[i] >= 2);
    }
    assert(intervals.empty());
    for (int x : seen) assert(x == 1);
}

void check_rotations(const std::string& s) {
    std::vector<int> expected(s.size());
    std::iota(expected.begin(), expected.end(), 0);
    auto rotate = [&](int i) { return s.substr(i) + s.substr(0, i); };
    std::stable_sort(expected.begin(), expected.end(), [&](int i, int j) {
        return rotate(i) < rotate(j);
    });
    assert(cyclic_shift_order(s) == expected);
    int lo = 0, hi = 0;
    for (int i = 0; i < int(s.size()); ++i) {
        if (rotate(i) < rotate(lo)) lo = i;
        if (rotate(i) > rotate(hi)) hi = i;
    }
    assert(min_rotation(s) == lo && max_rotation(s) == hi);
}

int main() {
    for (int code = 1; code < (1 << 12); ++code) {
        std::string s;
        for (int i = code; i > 1; i /= 2) s += (i & 1) ? '\xff' : '\0';
        check_rotations(s);
        check_tree(s);
    }
    std::mt19937 rng(787);
    for (int i = 0; i < 150; ++i) {
        std::string s(rng() % 126, 'a');
        for (auto& c : s) c = char(rng() % (i % 2 ? 4 : 256));
        if (i % 3 == 0) s += s;
        check_rotations(s);
        check_tree(s);
    }
    const SuffixArray unary(std::string(100000, 'a'));
    assert(unary.suffix_tree().size() == 100001);
}
