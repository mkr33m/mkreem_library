// g++ -std=c++20 -O3 -DNDEBUG -march=native -I. benchmarks/mp.cpp -o mp_bench
// ./mp_bench [text_length=1000000] [pattern_length=4096] [trials=9]
#include "String/MP.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

// 旧 String/MP.hpp と同じ値渡しと、従来の使用例と同じ失敗遷移。
vector<int> old_mp(string s) {
    int n = (int)s.size();
    vector<int> f(n + 1);
    f[0] = -1;
    for (int i = 0; i < n; ++i) {
        int j = f[i];
        while (j >= 0 && s[i] != s[j]) j = f[j];
        f[i + 1] = j + 1;
    }
    return f;
}

int old_count(const string& p, const vector<int>& f, const string& t) {
    int matches = 0, j = 0, m = (int)p.size();
    for (char c : t) {
        while (j >= 0 && (j == m || c != p[j])) j = f[j];
        ++j;
        if (j == m) ++matches;
    }
    return matches;
}

// GCC / Clang。配列全体を観測可能にし、反復間での計算の移動も抑える。
void consume(const vector<int>& f) {
    asm volatile("" : : "r"(f.data()), "r"(f.size()) : "memory");
}

void consume(int count) {
    asm volatile("" : : "r"(count) : "memory");
}

// 測定順を 1 つずつずらす。初回のウォームアップは除外する。
template<int N, class Run>
array<double, N> medians(int trials, Run run) {
    using Clock = chrono::steady_clock;
    array<vector<double>, N> times;
    array<double, N> result;
    for (int i = 0; i < N; ++i) run(i);
    for (int r = 0; r < trials; ++r) {
        for (int i = 0; i < N; ++i) {
            int k = (r + i) % N;
            auto start = Clock::now();
            asm volatile("" : : : "memory");
            run(k);
            auto stop = Clock::now();
            times[k].push_back(chrono::duration<double, milli>(stop - start).count());
        }
    }
    for (int k = 0; k < N; ++k) {
        auto& a = times[k];
        sort(a.begin(), a.end());
        result[k] = (a[(trials - 1) / 2] + a[trials / 2]) / 2;
    }
    return result;
}

void measure(const string& name, const string& p, const string& t, int trials) {
    if (old_mp(t) != MP(t)) throw runtime_error(name + " / MP mismatch");
    auto fail = old_mp(p);
    KMP basic(p), prepared(p);
    prepared.prepare_search();
    int hits = old_count(p, fail, t);
    if (basic.count(t) != hits || prepared.count(t) != hits) {
        throw runtime_error(name + " / count mismatch");
    }

    // 本文全体の失敗表構築 (旧版の引数コピーも含む)。
    auto build = medians<2>(trials, [&](int k) {
        if (k == 0) consume(old_mp(t));
        else consume(MP(t));
    });
    // 固定パターンの照合。失敗表構築と prepare_search は測定外。
    auto scan = medians<3>(trials, [&](int k) {
        if (k == 0) consume(old_count(p, fail, t));
        else if (k == 1) consume(basic.count(t));
        else consume(prepared.count(t));
    });
    cout << name << ',' << hits << ',' << build[0] << ',' << build[1]
         << ',' << scan[0] << ',' << scan[1] << ',' << scan[2] << '\n';
}

string repeat(const string& period, int n) {
    string s(n, ' ');
    for (int i = 0; i < n; ++i) s[i] = period[i % period.size()];
    return s;
}

} // namespace

int main(int argc, char** argv) {
    int n = argc > 1 ? stoi(argv[1]) : 1000000;
    int m = argc > 2 ? stoi(argv[2]) : 4096;
    int trials = argc > 3 ? stoi(argv[3]) : 9;
    if (m < 4 || n < m || n > 100000000 || trials < 1 || trials > 10000) {
        cerr << "Expected 4 <= m <= n <= 100000000 and 1 <= trials <= 10000\n";
        return 1;
    }
    cout << "# n=" << n << ", m=" << m << ", trials=" << trials << ", median ms\n"
         << "input,hits,old_mp_ms,mp_ms,old_count_ms,count_ms,prepared_count_ms\n"
         << fixed << setprecision(4);
    measure("unary", string(m, 'a'), string(n, 'a'), trials);
    measure("periodic", repeat("abac", m), repeat("abac", n), trials);
    mt19937 rng(123456789);
    for (int sigma : {26, 2}) {
        string p(m, 'a'), t(n, 'a');
        for (char& c : p) c += rng() % sigma;
        for (char& c : t) c += rng() % sigma;
        // ランダム入力にも完全一致を混ぜる。
        for (long long i = 0; i + m <= n; i += 32LL * m) t.replace(i, m, p);
        measure(sigma == 26 ? "lowercase" : "binary", p, t, trials);
    }
    // 大量の重複一致の直後に深い失敗遷移。次は完全一致と失敗を交互に置く。
    measure("dense_failure", string(m, 'a'), repeat(string(2 * m - 1, 'a') + 'b', n), trials);
    string prefix(m - 1, 'a');
    measure("deep_failure", prefix + 'b', repeat(prefix + 'b' + prefix + 'c', n), trials);
}
