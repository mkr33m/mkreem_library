// verification-helper: PROBLEM https://atcoder.jp/contests/abc381/tasks/abc381_e
#include "../../../Algorithm/OccurrenceIndex.hpp"
#include "../../../Others/FastIO.hpp"
#include <algorithm>
#include <string>
#include <vector>

int main() {
    FastIO io;
    int n, q;
    std::string s;
    if (!io.read(n, q, s)) return 1;
    const OccurrenceIndex idx(s);
    // first[k] は数字を k 個含む最短の接頭辞の長さ。
    std::vector<int> ones(n + 1), twos(n + 1), first{0};
    first.reserve(n + 1);
    for (int i = 0; i < n; ++i) {
        ones[i + 1] = ones[i] + (s[i] == '1');
        twos[i + 1] = twos[i] + (s[i] == '2');
        if (s[i] != '/') first.push_back(i + 1);
    }
    while (q--) {
        int l, r;
        if (!io.read(l, r)) return 1;
        --l;
        // ones[p] - ones[l] >= twos[r] - twos[p] となる最小の p を求め、
        // この境界の両側で最寄りの / だけを調べる。
        int p = std::max(l, first[ones[l] + twos[r]]);
        int i = idx.prev(p - 1, '/'), j = idx.next(p, '/');
        int ans = 0;
        if (l <= i) ans = 2 * (ones[i] - ones[l]) + 1;
        if (j != -1 && j < r) ans = std::max(ans, 2 * (twos[r] - twos[j]) + 1);
        io.write(ans);
    }
}
