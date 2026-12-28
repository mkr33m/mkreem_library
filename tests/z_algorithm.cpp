#include "String/ZAlgorithm.hpp"
#include "String/MP.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using namespace std;

template<class P, class T>
vector<int> naive(const P& p, const T& t) {
    vector<int> ans(t.size());
    for (size_t i = 0; i < t.size(); ++i) {
        size_t k = 0;
        while (k < p.size() && i + k < t.size() && p[k] == t[i + k]) ++k;
        ans[i] = int(k);
    }
    return ans;
}

void check(const string& s) {
    const auto z = z_algorithm(s);
    assert(z == naive(s, s));
    assert(z == z_algorithm(string_view(s)));
    assert(z == z_algorithm(s, s));
    const auto fail = MP(s);
    assert(z == mp_to_z(fail));
    assert(z_to_mp(z) == fail);
}

struct Symbol {
    int x;
    bool operator==(const Symbol& b) const { return x % 3 == b.x % 3; }
};

struct TooLong {
    size_t size() const { return INT_MAX; }
    int operator[](size_t) const { return 0; }
};

int main() {
    assert(z_algorithm("ababa") == vector<int>({5, 0, 3, 0, 1}));
    assert(z_algorithm("aba", "ababa") == vector<int>({3, 0, 3, 0, 1}));
    const char raw[] = {'a', 'a', 'b', 'a'};
    assert(z_algorithm(raw) == vector<int>({4, 1, 0, 1}));
    assert(z_algorithm("a\0a", raw) == vector<int>({1, 1, 0, 1}));
    check(string("a\0a\xff" "a\0a", 7));
    const vector<int> v = {INT_MIN, INT_MAX, INT_MIN, INT_MAX, INT_MIN};
    const int a[] = {INT_MIN, INT_MAX, INT_MIN};
    assert(z_algorithm<int>(v) == naive(v, v));
    assert(z_algorithm(a, v) == vector<int>({3, 0, 3, 0, 1}));
    const vector<Symbol> b = {{1}, {4}, {5}, {7}, {10}, {2}};
    assert(z_algorithm(b) == naive(b, b));
    array<double, 64> zeros{};
    zeros[31] = -0.0;
    assert(z_algorithm(zeros) == naive(zeros, zeros));
    const string bytes(65, char(255));
    const vector<unsigned char> u(65, 255);
    assert(z_algorithm(bytes, u) == naive(bytes, u));
    const vector<bool> bits = {false, true, false, true, true, false};
    assert(z_algorithm(bits) == naive(bits, bits));
    assert(z_algorithm(bits, bits) == naive(bits, bits));
    try {
        z_algorithm(TooLong{});
        assert(false);
    } catch (const length_error&) {}

    vector<string> words;
    for (int n = 0; n <= 11; ++n) {
        for (int mask = 0; mask < (1 << n); ++mask) {
            string s(n, '\0');
            for (int i = 0; i < n; ++i) s[i] = char((mask >> i) & 1);
            check(s);
            if (n <= 7) words.push_back(s);
        }
    }
    for (const auto& p : words) {
        for (const auto& t : words) assert(z_algorithm(p, t) == naive(p, t));
    }

    // 終端文字のない列で、各レーンから長い一致が始まる場合を調べる。
    for (int n = 22; n <= 55; ++n) {
        for (int offset = 0; offset < 16; ++offset) {
            vector<char> t(n, 'x');
            for (int i = offset; i < n; ++i) t[i] = char(254 + (i & 1));
            const string_view s(t.data(), t.size());
            const vector<unsigned char> u(t.begin(), t.end());
            assert(z_algorithm(s) == naive(s, s));
            assert(z_algorithm(t) == naive(t, t));
            assert(z_algorithm(u) == naive(u, u));
            for (int m = 1; m <= min(17, n - offset); ++m) {
                const auto p = s.substr(offset, m);
                const auto expected = naive(p, s);
                assert(z_algorithm(p, s) == expected);
                assert(z_algorithm(vector<char>(p.begin(), p.end()), t) == expected);
                assert(z_algorithm(vector<unsigned char>(p.begin(), p.end()), u) == expected);
            }
        }
    }

    for (int n = 1; n <= 129; ++n) {
        string t(n, 'a');
        t.back() = 'b';
        check(t);
        const string p(n, 'a');
        assert(z_algorithm(p, t) == naive(p, t));
    }

    mt19937 rng(42391);
    for (int trial = 0; trial < 1000; ++trial) {
        const int sigma = 2 + rng() % (trial % 2 ? 3 : 255);
        string s(rng() % 513, '\0');
        for (auto& c : s) c = char(rng() % sigma);
        check(s);
        const string_view p = string_view(s).substr(rng() % (s.size() + 1));
        assert(z_algorithm(p, s) == naive(p, s));
        const vector<short> q(p.begin(), p.end());
        const vector<int> t(s.begin(), s.end());
        assert(z_algorithm(q, t) == naive(q, t));
        assert(z_algorithm(t) == naive(t, t));
    }

    for (int period : {1, 2, 7, 32, 65}) {
        const int n = 200003, m = 90127;
        string t(n, '\0');
        for (int i = 0; i < n; ++i) t[i] = char(i % period);
        string p = t.substr(0, m);
        p.back() = 'x';
        const auto z = z_algorithm(t);
        const auto lcp = z_algorithm(p, t);
        for (int i = 0; i < n; ++i) {
            int len = i % period == 0 ? n - i : 0;
            assert(z[i] == len && lcp[i] == min(len, m - 1));
        }
    }
}
