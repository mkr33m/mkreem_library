// g++ -std=c++17 -O3 -DNDEBUG -march=native -I. benchmarks/z_algorithm.cpp -o z_bench
// ./z_bench [text_length=1000000] [pattern_length=4096] [trials=9]
#include "String/ZAlgorithm.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

// ACL と同じく既知の区間から下界を得て 1 要素ずつ延長。文字列の整数列への変換は省く。
// 2 列版はパターンの Z 配列を参照し、連結・番兵なしで比較する。
template<bool Extended, class S>
vector<int> scalar(const S& p, const S& t) {
    const int n = int(t.size()), m = int(p.size());
    vector<int> prefix;
    if constexpr (Extended) prefix = scalar<false>(p, p);
    vector<int> ans(n);
    const auto& z = Extended ? prefix : ans;
    for (int i = Extended ? 0 : 1, l = 0, r = 0; i < n; ++i) {
        int k = i < r ? min(r - i, z[i - l]) : 0;
        while (i + k < n && (!Extended || k < m) && p[k] == t[i + k]) ++k;
        ans[i] = k;
        if (i + k > r) l = i, r = i + k;
    }
    if (!Extended && n) ans[0] = n;
    return ans;
}

template<class Run>
void measure(const string& name, int trials, Run run) {
    using Clock = chrono::steady_clock;
    const auto ref = run(0);
    vector<double> times[2];
    // 初回は計測せず、以降は実行順を交替。検算と戻り値の破棄は計測外。
    for (int r = 0; r <= trials; ++r) {
        for (int j = 0; j < 2; ++j) {
            const int k = (r + j) % 2;
            const auto start = Clock::now();
            const auto z = run(k);
            const auto stop = Clock::now();
            if (z != ref) throw runtime_error(name + " mismatch");
            if (r) times[k].push_back(chrono::duration<double, milli>(stop - start).count());
        }
    }
    cout << name;
    for (auto& a : times) {
        sort(a.begin(), a.end());
        cout << ',' << (a[(trials - 1) / 2] + a[trials / 2]) / 2;
    }
    cout << '\n';
}

template<class S>
void compare(const string& name, const S& t, int m, int trials) {
    const S p(t.begin(), t.begin() + m);
    measure(name + ",z", trials, [&](int k) {
        return k ? z_algorithm(t) : scalar<false>(t, t);
    });
    measure(name + ",extend", trials, [&](int k) {
        return k ? z_algorithm(p, t) : scalar<true>(p, t);
    });
}

} // namespace

int main(int argc, char** argv) {
    const int n = argc > 1 ? stoi(argv[1]) : 1000000;
    const int m = argc > 2 ? stoi(argv[2]) : 4096;
    const int trials = argc > 3 ? stoi(argv[3]) : 9;
    if (m < 1 || n < m || n > 100000000 || trials < 1 || trials > 10000) {
        cerr << "Expected 1 <= m <= n <= 100000000 and 1 <= trials <= 10000\n";
        return 1;
    }
    cout << "# n=" << n << ", m=" << m << ", trials=" << trials << '\n'
         << "case,type,operation,scalar_ms,library_ms\n" << fixed << setprecision(3);
    mt19937 rng(7091);
    string s(n, 'a');
    auto test = [&](const string& name) {
        compare(name + ",string", s, m, trials);
        compare(name + ",int", vector<int>(s.begin(), s.end()), m, trials);
    };
    test("uniform");
    for (int alphabet : {2, 4, 26}) {
        for (auto& c : s) c = char('a' + rng() % alphabet);
        test("random" + to_string(alphabet));
    }
    for (const string period : {"ab", "abacaba", "aaaaaaabaaaaaaaaa"}) {
        for (int i = 0; i < n; ++i) s[i] = period[i % period.size()];
        test("period" + to_string(period.size()));
    }
    for (int i = 256; i < n; i += 257) s[i] = 'x';
    test("perturbed");
}
