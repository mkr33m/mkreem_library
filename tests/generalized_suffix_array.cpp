#include "../String/GeneralizedSuffixArray.hpp"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace {
std::mt19937 rng(123456789);
int pick(int n) { return static_cast<int>(rng() % n); }

int naive_lcp(std::string_view a, std::string_view b) {
    int h = 0;
    while (!a.empty() && !b.empty() && a.front() == b.front()) {
        ++h;
        a.remove_prefix(1);
        b.remove_prefix(1);
    }
    return h;
}

std::string naive_common(const std::vector<std::string>& strings) {
    if (strings.empty()) return {};
    std::string best;
    const auto& s = strings.front();
    for (std::size_t i = 0; i < s.size(); ++i) {
        for (std::size_t len = 1; i + len <= s.size(); ++len) {
            const auto part = s.substr(i, len);
            if (len < best.size() || (len == best.size() && part >= best)) continue;
            bool ok = true;
            for (const auto& t : strings)
                if (t.find(part) == std::string::npos) ok = false;
            if (ok) best = part;
        }
    }
    return best;
}

void check_common(const std::vector<std::string>& strings, const GeneralizedSuffixArray& sa,
                  const std::string& best) {
    const auto [starts, len] = sa.longest_common_substring();
    assert(starts.size() == strings.size());
    assert(len == static_cast<int>(best.size()));
    for (int a = 0; a < sa.string_count(); ++a) {
        assert(0 <= starts[a] && starts[a] + len <= sa.length(a));
        assert(strings[a].substr(starts[a], len) == best);
        if (len == 0) assert(starts[a] == 0);
    }
    if (strings.size() == 2) {
        const auto [i, j, h] = longest_common_substring(strings[0], strings[1]);
        assert(h == len);
        assert(0 <= i && i + h <= sa.length(0));
        assert(0 <= j && j + h <= sa.length(1));
        assert(strings[0].substr(i, h) == best);
        assert(strings[1].substr(j, h) == best);
        if (h == 0) assert(i == 0 && j == 0);
    }
}

void check(const std::vector<std::string>& strings) {
    const GeneralizedSuffixArray sa(strings);
    const int count = static_cast<int>(strings.size());
    assert(sa.string_count() == count);
    check_common(strings, sa, naive_common(strings));

    std::vector<std::tuple<std::string_view, int, int>> expected;
    for (int a = 0; a < count; ++a) {
        assert(sa.length(a) == static_cast<int>(strings[a].size()));
        for (int i = 0; i < sa.length(a); ++i)
            expected.emplace_back(std::string_view(strings[a]).substr(i), a, i);
    }
    std::sort(expected.begin(), expected.end());
    assert(sa.size() == static_cast<int>(expected.size()));
    for (int k = 0; k < sa.size(); ++k) {
        const auto [suffix, a, i] = expected[k];
        assert(sa[k] == std::make_pair(a, i));
        assert(sa.rank(a, i) == k);
        if (k > 0) assert(sa.adjacent_lcp(k - 1) == naive_lcp(std::get<0>(expected[k - 1]), suffix));
    }
    for (int a = 0; a < count; ++a) {
        for (int b = 0; b < count; ++b) {
            for (int i = 0; i <= sa.length(a); ++i) {
                for (int j = 0; j <= sa.length(b); ++j) {
                    auto x = std::string_view(strings[a]).substr(i);
                    auto y = std::string_view(strings[b]).substr(j);
                    assert(sa.lcp(a, i, b, j) == naive_lcp(x, y));
                    const int r = i + pick(sa.length(a) - i + 1);
                    const int t = j + pick(sa.length(b) - j + 1);
                    x = x.substr(0, r - i);
                    y = y.substr(0, t - j);
                    assert(sa.compare(a, i, r, b, j, t) == (x > y) - (x < y));
                    assert(sa.equal(a, i, r, b, j, t) == (x == y));
                }
            }
        }
    }
}
} // namespace

int main() {
    check({});
    check({""});
    check({"", "", ""});
    check({"banana", "ananas", "bandana"});
    check({"ba", "ab", "baab"});
    check({"a", "aa", "aaa", "aaaa"});
    check({"aba", "aba", "aba"});
    check({"xyz", "", "xyz"});
    check({std::string("\0\xff\x80", 3), std::string("\xff\x80\0", 3)});

    std::vector<std::string> words{""};
    for (int i = 1; i < 31; ++i) words.push_back(words[(i - 1) / 2] + char('a' + i % 2));
    for (const auto& a : words)
        for (const auto& b : words) check({a, b});

    for (int trial = 0; trial < 1000; ++trial) {
        std::vector<std::string> strings(1 + pick(6));
        for (auto& s : strings) {
            s.resize(pick(11));
            for (auto& c : s) c = static_cast<char>(pick(4) * 85);
        }
        check(strings);
    }

    std::string bytes;
    for (int i = 0; i < 256; ++i) bytes.push_back(static_cast<char>(i));
    const std::vector<std::string> many(300, bytes);
    const GeneralizedSuffixArray sa(many);
    check_common(many, sa, bytes);
    for (int k = 0; k < sa.size(); ++k)
        assert(sa[k] == std::make_pair(k % 300, k / 300));
    assert(sa.lcp(0, 1, 299, 1) == 255);
    std::cout << "GeneralizedSuffixArray tests passed\n";
}
