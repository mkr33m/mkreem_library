// verification-helper: PROBLEM https://judge.yosupo.jp/problem/staticrmq
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <limits>
#include <vector>
#include "../../../Algorithm/RollbackMo.hpp"

namespace {
// 入力はすべて非負整数。
int read_int() {
    static char buffer[1 << 16];
    static std::size_t pos = 0, end = 0;
    int x = 0;
    bool started = false;
    for (;;) {
        if (pos == end) {
            pos = 0;
            end = std::fread(buffer, 1, sizeof(buffer), stdin);
            if (!end) return x;
        }
        char c = buffer[pos++];
        if (c < '0') {
            if (started) return x;
        } else {
            x = x * 10 + (c - '0');
            started = true;
        }
    }
}
}

int main() {
    const int n = read_int(), q = read_int();
    std::vector<int> a(n), ans(q);
    for (int& x : a) x = read_int();
    const int inf = std::numeric_limits<int>::max();
    int minimum = inf;
    // 小ブロック内の前方・後方最小値を用意し、変更区間の両端を定数時間で追加する。
    constexpr int b = 32;
    std::vector<int> pref = a, suff = a, mins((n + b - 1) / b);
    for (int i = 0; i < n; i += b) {
        int end = std::min(i + b, n);
        for (int j = i + 1; j < end; ++j) pref[j] = std::min(pref[j - 1], a[j]);
        for (int j = end - 1; j > i; --j) suff[j - 1] = std::min(suff[j], a[j - 1]);
        mins[i / b] = suff[i];
    }
    auto add = [&](int l, int r) {
        int x = minimum;
        int left = l / b, right = (r - 1) / b;
        if (left == right) {
            for (int i = l; i < r; ++i) x = std::min(x, a[i]);
        } else {
            x = std::min(x, std::min(suff[l], pref[r - 1]));
            for (int i = left + 1; i < right; ++i) x = std::min(x, mins[i]);
        }
        minimum = x;
    };
    RollbackMo mo(n, add, [&] { return minimum; }, [&](int x) { minimum = x; });
    mo.reserve(q);
    for (int i = 0; i < q; ++i) {
        int l = read_int(), r = read_int();
        mo.add_query(l, r);
    }
    mo.solve_batch([&](int i) { ans[i] = minimum; });

    std::vector<char> buf(11 * q + 1);
    auto p = buf.data();
    for (int x : ans) {
        p = std::to_chars(p, buf.data() + buf.size(), x).ptr;
        *p++ = '\n';
    }
    std::fwrite(buf.data(), 1, p - buf.data(), stdout);
}
