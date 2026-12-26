#include "String/EditDistance.hpp"
#include "String/LCS.hpp"

#include <algorithm>
#include <cassert>
#include <climits>
#include <numeric>
#include <random>
#include <string>
#include <vector>

namespace {
template<class S>
void check(const S& a, const S& b) {
    const int n = int(a.size()), m = int(b.size());
    std::vector<int> d(m + 1), lcs(m + 1);
    std::iota(d.begin(), d.end(), 0);
    for (int i = 0; i < n; ++i) {
        int prev_d = d[0], prev_lcs = 0;
        d[0] = i + 1;
        for (int j = 0; j < m; ++j) {
            const int up_d = d[j + 1], up_lcs = lcs[j + 1];
            const bool eq = a[i] == b[j];
            d[j + 1] = std::min(prev_d + !eq, 1 + std::min(d[j], up_d));
            lcs[j + 1] = eq ? prev_lcs + 1 : std::max(lcs[j], up_lcs);
            prev_d = up_d;
            prev_lcs = up_lcs;
        }
    }
    assert(edit_distance(a, b) == d[m]);
    for (int k : {0, 1, 32, 33, 63, 64, 65, std::max(0, d[m] - 1), d[m], d[m] + 1, INT_MAX}) {
        assert(edit_distance_bounded(a, b, k) == (d[m] <= k ? d[m] : k + 1));
    }
    int x = 0, y = 0, cost = 0;
    for (auto [op, i, j] : edit_script(a, b)) {
        assert(i == (op == EditOperation::Insert ? -1 : x));
        assert(j == (op == EditOperation::Erase ? -1 : y));
        assert(i < n && j < m);
        if (i >= 0 && j >= 0) {
            assert(op == (a[i] == b[j] ? EditOperation::Match : EditOperation::Replace));
        }
        x += i >= 0;
        y += j >= 0;
        cost += op != EditOperation::Match;
    }
    assert(x == n && y == m && cost == d[m]);
    assert(lcs_length(a, b) == lcs[m]);
    S seq;
    int pi = -1, pj = -1;
    for (auto [i, j] : lcs_indices(a, b)) {
        assert(pi < i && i < n && pj < j && j < m && a[i] == b[j]);
        seq.push_back(a[i]);
        pi = i;
        pj = j;
    }
    assert(int(seq.size()) == lcs[m] && longest_common_subsequence(a, b) == seq);
}
} // namespace

int main() {
    std::mt19937 rng(12345);
    auto bytes = [&](int n) {
        std::string s(n, '\0');
        for (char& c : s) c = char(rng() % 8);
        return s;
    };
    // 接頭辞・接尾辞を除いた後の長さを固定し、最上位ビットも一致させる。
    for (int m : {1, 2, 31, 63, 64, 65, 127, 128, 129, 257}) {
        for (int t = 0; t < 20; ++t) {
            auto a = bytes(m + 2 + rng() % 100), b = bytes(m);
            a.front() = a.back() = '\xff';
            a[a.size() - 2] = b.back();
            check(a, b);
            check("prefix" + b + "suffix", "prefix" + a + "suffix");
        }
    }
    check(bytes(0), bytes(64));
    check(bytes(2049), bytes(1537));
    check(std::string(1025, 'a'), std::string(513, 'b'));

    // 広い整数と狭い整数を混ぜ、復元の途中で記号表の方式や語数が変わる場合を調べる。
    for (int m : {63, 64, 65, 257, 1025}) {
        std::vector<int> a(m + 19), b(m);
        for (int i = 0; i < int(a.size()); ++i) a[i] = int(rng() % 7) - 3;
        for (int i = 0; i < m; ++i) b[i] = int(rng() % 7) - 3;
        for (int i = 0; i < m / 2; i += 3) a[i] = b[i + 1] = INT_MAX - i;
        b.front() = INT_MIN;
        a.back() = b.back() + 256;
        check(a, b);
        check(b, a);
    }
}
