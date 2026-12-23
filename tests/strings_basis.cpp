#include "Others/macros.hpp"
#include "Math/XorBasis.hpp"
#include "String/Trie.hpp"
#include "String/Manacher.hpp"
#include "String/LCS.hpp"
#include "String/EditDistance.hpp"

#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdint>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace {
std::mt19937 engine(20261223);
int draw(int k) { return int(engine() % k); }

std::string word(int n, int alphabet = 3) {
    std::string s(n, 'a');
    for (auto& c : s) c += draw(alphabet);
    return s;
}

void check_basis() {
    XorBasis<> full;
    for (int i = 0; i < 64; ++i) {
        assert(full.insert(ULLONG_MAX << i));
        assert(!full.insert(ULLONG_MAX << i));
    }
    assert(full.rank() == 64 && full.kth_smallest(ULLONG_MAX) == ULLONG_MAX);
    assert(full.max_xor(123) == ULLONG_MAX && full.min_xor(123) == 0);
    full.clear();
    assert(full.empty() && full.kth_smallest(0, 35) == 35);
    assert(full.insert(1ULL << 63) && full.insert(1));
    assert(full.kth_smallest(3) == (1ULL << 63) + 1);

    for (int t = 0; t < 500; ++t) {
        XorBasis<int, 9> b, first, second;
        std::set<int> reachable{0};
        const int n = draw(12);
        for (int i = 0; i < n; ++i) {
            const int x = draw(512);
            (i % 2 ? first : second).insert(x);
            assert(b.insert(x) == !reachable.count(x));
            const auto old = reachable;
            for (int y : old) reachable.insert(x ^ y);
            assert((1u << b.rank()) == reachable.size());
        }
        first.merge(second);
        assert(b.basis() == first.basis());
        b.merge(b);
        assert(!b.contains(-1) && !b.contains(512));
        for (int x = 0; x < 512; ++x) assert(b.contains(x) == bool(reachable.count(x)));
        const int mask = draw(512);
        std::vector<int> expected;
        for (int x : reachable) expected.push_back(x ^ mask);
        std::sort(expected.begin(), expected.end());
        assert(b.min_xor(mask) == expected.front() && b.max_xor(mask) == expected.back());
        for (int i = 0; i < int(expected.size()); ++i) assert(b.kth_smallest(i, mask) == expected[i]);
    }
}

void check_trie() {
    Trie<> trie;
    trie.insert("", 4);
    assert(trie.count_prefix("") == 4 && trie.erase_all("") == 4 && trie.empty());
    trie.insert("ab");
    assert(trie.longest_prefix("abC") == 2 && !trie.contains("aC"));
    assert(trie.lcp_sum("aC") == 1);
    trie.clear();
    std::map<std::string, int> counts;
    for (int t = 0; t < 5000; ++t) {
        auto s = word(draw(7));
        const int m = 1 + draw(5);
        if (draw(2)) {
            counts[s] += m;
            assert(trie.insert(s, m) == counts[s]);
        } else {
            const int removed = std::min(m, counts[s]);
            assert(trie.erase(s, m) == removed);
            if (!(counts[s] -= removed)) counts.erase(s);
        }
        assert(trie.count(s) == (counts.count(s) ? counts.at(s) : 0));
        const auto q = word(draw(8));
        int best = 0, prefix = 0, size = 0;
        long long total = 0;
        std::vector<std::pair<int, int>> expected, actual;
        for (const auto& [key, cnt] : counts) {
            int len = 0;
            while (len < int(std::min(key.size(), q.size())) && q[len] == key[len]) ++len;
            size += cnt;
            total += len * cnt;
            best = std::max(best, len);
            if (len == int(q.size())) prefix += cnt;
            if (len == int(key.size())) expected.emplace_back(len, cnt);
        }
        trie.for_each_prefix(q, [&](int len, int cnt) { actual.emplace_back(len, cnt); });
        assert(actual == expected && trie.longest_prefix(q) == (expected.empty() ? -1 : expected.back().first));
        assert(trie.lcp_sum(q) == total && trie.max_lcp(q) == best);
        assert(trie.size() == size && trie.distinct_size() == int(counts.size()));
        assert(trie.count_prefix(q) == prefix);
    }
    Trie<256, 0> bytes;
    std::string s("\xff\0Z", 3);
    bytes.insert(s);
    assert(bytes.lcp_sum(std::string_view(s)) == 3 && bytes.erase(s) == 1);
    Trie<3, -1> ints(100);
    int arr[] = {1, -1, 0};
    for (int i = 0; i < 100; ++i) {
        assert(ints.insert(arr, 2) == 2);
        assert(ints.erase_all(arr) == 2);
    }
}

void check_manacher() {
    assert((manacher("abba") == std::vector<int>{1, 0, 1, 4, 1, 0, 1}));
    Manacher p;
    assert(p.is_palindrome(0, 0));
    for (int t = 0; t < 1000; ++t) {
        const int n = draw(50);
        const auto s = word(n, 1 + draw(5));
        p.build(s);
        std::pair<int, int> longest{0, 0};
        std::vector<int> lengths(n ? 2 * n - 1 : 0);
        int count = 0;
        for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) {
            const bool pal = std::equal(s.begin() + l, s.begin() + r, s.rbegin() + n - r);
            assert(p.is_palindrome(l, r) == pal);
            if (!pal || l == r) continue;
            ++count;
            if (r - l > longest.second - longest.first) longest = {l, r};
            int& d = lengths[l + r - 1];
            d = std::max(d, r - l);
        }
        assert(p.longest() == longest && p.count() == count && p.lengths() == lengths);
    }
    p.build(std::vector<int>(100000, -20));
    assert(p.count() == 5000050000LL && p.is_palindrome(0, 100000));
}

template<class S>
void compare(const S& a, const S& b) {
    const int n = int(a.size()), m = int(b.size());
    std::vector<int> lcs(m + 1), dist(m + 1);
    std::iota(dist.begin(), dist.end(), 0);
    for (int i = 0; i < n; ++i) {
        auto old = lcs, prev = dist;
        dist[0] = i + 1;
        for (int j = 0; j < m; ++j) {
            const int same = a[i] == b[j];
            lcs[j + 1] = std::max({old[j] + same, old[j + 1], lcs[j]});
            dist[j + 1] = 1 + std::min({prev[j] - same, prev[j + 1], dist[j]});
        }
    }
    assert(lcs_length(a, b) == lcs[m]);
    assert(edit_distance(a, b) == dist[m]);
    for (int k : {0, 1, 2, 5, 10, 20, 32, 33, std::max(0, dist[m] - 1), dist[m], INT_MAX}) {
        assert(edit_distance_bounded(a, b, k) == (dist[m] <= k ? dist[m] : k + 1));
    }
    int pi = -1, pj = -1;
    S sequence;
    for (auto [i, j] : lcs_indices(a, b)) {
        assert(pi < i && pj < j && i < n && j < m && a[i] == b[j]);
        sequence.push_back(a[i]);
        pi = i;
        pj = j;
    }
    assert(int(sequence.size()) == lcs[m] && sequence == longest_common_subsequence(a, b));
    int x = 0, y = 0, cost = 0;
    for (auto [op, i, j] : edit_script(a, b)) {
        assert(i == (op == EditOperation::Insert ? -1 : x++));
        assert(j == (op == EditOperation::Erase ? -1 : y++));
        if (op == EditOperation::Match) assert(a[i] == b[j]);
        else ++cost;
    }
    assert(x == n && y == m && cost == dist[m]);
}

void check_dp() {
    assert(longest_common_subsequence("abc", "zabac") == "abc");
    assert(edit_distance("kitten", "sitting") == 3);
    int a[] = {-2, 3, 7};
    assert(lcs_length(a, std::vector<long long>{-2, 7, 8}) == 2);
    assert(edit_distance(a, std::vector<long long>{-2, 7, 8}) == 2);
    std::vector<std::string> binary;
    for (int i = 1; i < 64; ++i) {
        auto& s = binary.emplace_back();
        for (int j = i; j > 1; j /= 2) s.push_back('a' + j % 2);
    }
    for (const auto& x : binary) for (const auto& y : binary) compare(x, y);
    for (int n : {1, 2, 31, 63, 64, 65, 127, 128, 129, 300}) {
        for (int m : {0, 1, 2, 63, 64, 65, 127, 128, 129, 301}) {
            compare(word(n), word(m));
            compare(std::string(n, 'a'), std::string(m, 'b'));
        }
    }
    for (int t = 0; t < 500; ++t) {
        const int n = draw(160), m = draw(160);
        auto s = word(n);
        auto r = s;
        for (int k = draw(18); k > 0; --k) {
            if (draw(2) || r.empty()) r.insert(draw(int(r.size()) + 1), 1, 'z');
            else r.erase(draw(int(r.size())), 1);
        }
        compare(s, r);
        std::vector<int> x(n), y(m);
        for (auto& v : x) v = draw(3) ? draw(4) : int(engine());
        for (auto& v : y) v = draw(3) ? draw(4) : int(engine());
        compare(x, y);
    }
    compare(std::string("\x00\xff", 2), std::string("\xff\x00\xfe", 3));
    compare(std::vector<int>{INT_MIN, 0, INT_MAX}, std::vector<int>{INT_MAX, 0, INT_MIN});
    compare(std::vector<std::uint64_t>{0, UINT64_MAX, UINT64_MAX - 1, 0},
            std::vector<std::uint64_t>{UINT64_MAX, UINT64_MAX - 1});
    for (int t = 0; t < 40; ++t) {
        const auto s = word(2200 + draw(500), 1 + draw(6));
        auto x = s;
        for (int k = draw(110); k > 0; --k) {
            if (draw(2)) x.insert(draw(int(x.size()) + 1), 1, 'Z');
            else x.erase(draw(int(x.size())), 1);
        }
        const int d = edit_distance(s, x);
        for (int k : {32, 33, 63, 64, 65, 100}) {
            assert(edit_distance_bounded(s, x, k) == std::min(k + 1, d));
        }
    }
    const std::string large(500000, 'a');
    assert(edit_distance_bounded("x" + large, large + "y", 2) == 2);
}
} // namespace

int main() {
    check_basis();
    check_trie();
    check_manacher();
    check_dp();
}
