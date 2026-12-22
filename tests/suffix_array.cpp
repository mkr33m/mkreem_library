#include "../String/SuffixArray.hpp"

#include <algorithm>
#include <cassert>
#include <climits>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {
using Range = std::pair<int, int>;
constexpr Range missing{-1, -1};

template <class Seq>
Seq slice(const Seq& s, int l, int r) {
    assert(0 <= l && l <= r && r <= int(s.size()));
    return Seq(s.begin() + l, s.begin() + r);
}

template <class Seq>
int common(const Seq& s, int i, const Seq& t, int j) {
    int h = 0;
    while (i + h < int(s.size()) && j + h < int(t.size()) && s[i + h] == t[j + h]) {
        ++h;
    }
    return h;
}

template <class Seq, class Index>
void check_search(const Seq& s, const Index& a, const Seq& p, int start = -1) {
    const int n = int(s.size()), m = int(p.size());
    int lo = 0;
    std::vector<int> hits;
    for (int i : a.sa) {
        const auto prefix = slice(s, i, std::min(n, i + m));
        lo += prefix < p;
        if (prefix == p) hits.push_back(i);
    }
    const int count = int(hits.size()), hi = lo + count;
    const int first = count ? *std::min_element(hits.begin(), hits.end()) : -1;
    const int last = count ? *std::max_element(hits.begin(), hits.end()) : -1;
    assert(a.lower_bound(p) == lo);
    assert(a.upper_bound(p) == hi);
    assert(a.equal_range(p) == Range(lo, hi));
    assert(a.contains(p) == (count != 0));
    assert(a.count(p) == count);
    assert(a.locate(p) == hits);
    assert(a.find_first(p) == first);
    assert(a.find_last(p) == last);
    if (start >= 0) {
        const int end = start + m;
        assert(a.lower_bound(start, end) == lo);
        assert(a.upper_bound(start, end) == hi);
        assert(a.equal_range(start, end) == Range(lo, hi));
        assert(a.contains(start, end) == (count != 0));
        assert(a.count(start, end) == count);
        assert(a.locate(start, end) == hits);
        assert(a.find_first(start, end) == first);
        assert(a.find_last(start, end) == last);
    }
}

template <class Seq, class Index>
void check_substrings(const Seq& s, const Index& a) {
    const int n = int(s.size());
    std::map<Seq, std::vector<int>> occ;
    for (int l = 0; l <= n; ++l) {
        for (int r = l; r <= n; ++r) {
            const auto p = slice(s, l, r);
            if (l < r) occ[p].push_back(l);
            check_search(s, a, p, l);
            for (int x = 0; x <= n; ++x) {
                for (int y = x; y <= n; ++y) {
                    const auto q = slice(s, x, y);
                    const int h = common(p, 0, q, 0);
                    assert(a.lcp(l, r, x, y) == h);
                    assert(a.is_prefix(l, r, x, y) == (h == r - l));
                    assert(a.equal(l, r, x, y) == (p == q));
                    assert(a.less(l, r, x, y) == (p < q));
                    const int cmp = a.compare(l, r, x, y);
                    assert((cmp < 0) == (p < q) && (cmp > 0) == (p > q));
                }
            }
        }
    }
    assert(a.count_distinct_substrings() == (long long)occ.size());
    assert(a.kth_substring(-1) == missing);
    long long index = 0;
    std::vector<int> by_length(n + 1), unique(n, -1), longest(n + 2);
    for (const auto& [word, positions] : occ) {
        const auto [l, r] = a.kth_substring(index++);
        assert(slice(s, l, r) == word);
        const int len = int(word.size());
        ++by_length[len];
        if (positions.size() == 1) {
            int& best = unique[positions.front()];
            if (best < 0 || len < best) best = len;
        }
        for (int k = 1; k <= int(positions.size()); ++k) {
            longest[k] = std::max(longest[k], len);
        }
    }
    assert(a.kth_substring(index) == missing);
    assert(a.shortest_unique_substrings() == unique);
    assert(a.distinct_substrings_by_length() == by_length);
    assert(a.longest_repeated_substring() == a.longest_repeated_substring(2));
    for (int k = 1; k <= n + 1; ++k) {
        const auto result = a.longest_repeated_substring(k);
        if (longest[k] == 0) {
            assert(result == missing);
        } else {
            const auto [l, r] = result;
            assert(r - l == longest[k]);
            assert(int(occ.at(slice(s, l, r)).size()) >= k);
        }
    }
}

template <class Seq>
void check(const Seq& s) {
    const int n = int(s.size());
    std::vector<int> sa(n), rank(n), lcp;
    std::iota(sa.begin(), sa.end(), 0);
    std::vector<Seq> suffix;
    for (int i = 0; i <= n; ++i) suffix.push_back(slice(s, i, n));
    std::sort(sa.begin(), sa.end(), [&](int i, int j) { return suffix[i] < suffix[j]; });
    for (int k = 0; k < n; ++k) {
        rank[sa[k]] = k;
        if (k) lcp.push_back(common(s, sa[k - 1], s, sa[k]));
    }
    assert(suffix_array(s) == sa);
    assert(lcp_array(s) == lcp);
    assert(lcp_array(s, sa) == lcp);
    const auto [p, q, h] = suffix_array_with_lcp(s);
    assert(p == sa && q == rank && h == lcp);
    const SuffixArray a(s);
    assert(a.size() == n && a.empty() == s.empty());
    assert(a.text() == s);
    assert(a.sa == sa && a.rank == rank && a.lcp_array == lcp);
    for (int i = 0; i < n; ++i) {
        assert(a[i] == sa[i] && a.rank_of(i) == rank[i]);
    }

    long long sum = 0;
    std::vector<long long> sums(n);
    for (int i = 0; i <= n; ++i) {
        for (int j = 0; j <= n; ++j) {
            const int expected = common(s, i, s, j);
            assert(a.lcp(i, j) == expected);
            assert(a.suffix_less(i, j) == (suffix[i] < suffix[j]));
            if (i < n) sums[i] += expected;
            if (i < j) sum += expected;
        }
    }
    assert(a.lcp_sum() == sum);
    assert(a.lcp_sums() == sums);
    if (n <= 11) {
        check_substrings(s, a);
    } else {
        for (int i : {0, n / 3, n / 2, n - 1}) {
            check_search(s, a, suffix[i], i);
            check_search(s, a, slice(s, i, std::min(i + 3, n)), i);
        }
    }
    Seq longer(s);
    longer.push_back({});
    check_search(s, a, longer);
}

void check_large() {
    constexpr int n = 100000;
    constexpr long long total = 1LL * n * (n + 1) / 2;
    const SuffixArray same(std::string(n, 'a'));
    same.build_rmq();
    same.build_rmq();
    assert(same.lcp_sum() == total * (n - 1) / 3);
    assert(same.lcp_sum<__int128>() == total * (n - 1) / 3);
    assert(same.lcp_sums().front() == total);
    assert(same.lcp(0, 1) == n - 1 && same.lcp(0, n - 1) == 1);
    assert(same.count(std::string(n / 2, 'a')) == n / 2 + 1);
    assert(same.count(1, n) == 2);
    assert(same.count_distinct_substrings() == n);
    std::vector<int> v(n);
    std::iota(v.begin(), v.end(), 0);
    const SuffixArray distinct(v, n - 1);
    assert(distinct.count_distinct_substrings() == total);
    assert(distinct.kth_substring(total - 1) == Range(n - 1, n));
    assert(distinct.kth_substring(total) == missing);
}

} // namespace

int main() {
    const SuffixArray banana("banana");
    assert(banana.count("ana") == 2 && banana.find_first("ana") == 1);
    assert(banana.find_last("ana") == 3 && !banana.contains("anas"));
    assert(suffix_array("banana") == banana.sa);
    assert(lcp_array("banana", banana.sa) == banana.lcp_array);
    const std::string_view bytes("\0\xff\0\x80", 4);
    const SuffixArray view(bytes);
    assert(suffix_array(bytes) == std::vector<int>({2, 0, 3, 1}));
    assert(lcp_array(bytes) == std::vector<int>({1, 0, 0}));
    assert(view.sa == suffix_array(bytes) && view.count(bytes.substr(0, 1)) == 2);
    check(std::string("mississippi"));
    check(std::vector<std::string>{"ab", "a", "ab", "a", "c"});
    check(std::vector<long long>{LLONG_MIN, LLONG_MAX, 0, -1, LLONG_MAX, LLONG_MIN});
    check(std::vector<int>{INT_MAX, INT_MIN, INT_MAX, 0, -1});
    std::vector<std::string> small;
    for (int mask = 1; mask < (1 << 9); ++mask) {
        std::string s;
        for (int x = mask; x > 1; x >>= 1) {
            s.push_back((x & 1) ? '\xff' : '\0');
        }
        check(s);
        if (s.size() <= 5) small.push_back(s);
    }
    for (const auto& s : small) {
        const SuffixArray a(s);
        for (const auto& t : small) {
            check_search(s, a, t);
        }
    }
    // 小さい列の経路だけでなく、SA-IS の誘導・縮約に対しても全パターンを比較。
    for (int mask = 0; mask < (1 << 12); ++mask) {
        std::string s(129, 'a');
        for (int i = 0; i < 129; ++i) s[i] += (mask >> (i % 12)) & 1;
        const std::string_view view(s);
        std::vector<int> expected(129);
        std::iota(expected.begin(), expected.end(), 0);
        std::sort(expected.begin(), expected.end(), [&](int i, int j) {
            return view.substr(i) < view.substr(j);
        });
        assert(suffix_array(s) == expected);
    }

    std::mt19937 rng(3737);
    for (int n : {0, 1, 2, 3, 7, 9, 10, 11, 15, 16, 17, 31, 32, 33, 39, 40, 41,
                  63, 64, 65, 127, 128, 129, 255, 256, 257}) {
        for (int sigma : {1, 2, 3, 26, 256}) {
            std::vector<int> v(n);
            for (int& x : v) x = int(rng() % sigma);
            const std::string s(v.begin(), v.end());
            check(s);
            check(v);
            const SuffixArray a(v, sigma - 1);
            assert(a.sa == suffix_array(v, sigma - 1));
            const auto [sa, rank, lcp] = suffix_array_with_lcp(v, sigma - 1);
            assert(sa == a.sa && rank == a.rank && lcp == a.lcp_array);
            assert(a.sa == suffix_array(s) && a.lcp_array == lcp_array(s));
            check_search(v, a, std::vector<int>{-1});
            check_search(v, a, std::vector<int>{sigma});
        }
        std::string periodic(n, 'a');
        for (int i = 0; i < n; ++i) periodic[i] = "ababa"[i % 5];
        check(periodic);
    }
    // 巨大な値域をもつ列。全桁を使う整数と重複を混ぜて圧縮を検査する。
    for (int n : {1023, 1024, 1025}) {
        std::vector<long long> wide(n);
        for (int i = 0; i < n; ++i) {
            wide[i] = i % 3 ? static_cast<long long>(rng()) << 24 : LLONG_MIN;
        }
        wide.back() = LLONG_MAX;
        check(wide);
    }
    const std::vector<int> sparse{INT_MAX, 0, 1, 0, INT_MAX};
    assert(suffix_array(sparse, INT_MAX) == suffix_array(sparse));
    // 長い共通接頭辞があるパターンと、末尾 1 文字だけ変えたパターンを比較。
    for (int trial = 0; trial < 100; ++trial) {
        std::string s(150 + rng() % 200, 'a');
        for (char& c : s) c += char(rng() % 3);
        s += s;
        const SuffixArray a(s);
        for (int j = 0; j < 8; ++j) {
            const int l = int(rng() % s.size());
            const int r = l + int(rng() % (s.size() - l + 1));
            auto p = slice(s, l, r);
            check_search(s, a, p, l);
            if (!p.empty()) {
                p.back() += (j % 2 == 0 ? 1 : -1);
                check_search(s, a, p);
            }
        }
    }
    // 先頭バイトの境界。途中の空バケットと 0xff の次も検査する。
    for (int n : {255, 256, 257, 4096}) {
        std::string s(n, '\0');
        for (auto& c : s) c = char((rng() % 86) * 3);
        const SuffixArray a(s);
        for (int c = 0; c < 256; ++c) check_search(s, a, std::string(1, char(c)));
    }
    const std::string run(1024, 'x');
    const std::string block = run + "a" + run + "b" + run;
    const SuffixArray repeated(block);
    for (int len : {7, 8, 9, 31, 32, 33, 63, 64, 65, 1023, 1024}) {
        for (char c : {'a', 'b', 'c', 'x', 'y'}) {
            check_search(block, repeated, run.substr(0, len) + c);
        }
    }
    check_large();
    std::cout << "Suffix array tests passed\n";
}
