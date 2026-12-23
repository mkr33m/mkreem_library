// g++ -std=c++17 -O3 -march=native -I. benchmarks/strings_basis.cpp -o bench
#include "Math/XorBasis.hpp"
#include "String/Trie.hpp"
#include "String/Manacher.hpp"
#include "String/LCS.hpp"
#include "String/EditDistance.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>

namespace {
std::mt19937_64 engine(12345);
std::string word(int n, int alphabet) {
    std::string s(n, 'a');
    for (char& c : s) c += engine() % alphabet;
    return s;
}
template<class F>
void measure(const char* label, F f) {
    using Clock = std::chrono::steady_clock;
    double times[5];
    std::uint64_t result = 0;
    for (auto& t : times) {
        const auto begin = Clock::now();
        result += f();
        t = std::chrono::duration<double, std::milli>(Clock::now() - begin).count();
    }
    std::sort(times, times + 5);
    std::cout << label << '\t' << times[2] << " ms\t" << result << '\n';
}

template<bool Edit>
int naive(const std::string& a, const std::string& b) {
    std::vector<int> row(b.size() + 1);
    if (Edit) std::iota(row.begin(), row.end(), 0);
    for (char x : a) {
        int diag = row[0];
        if (Edit) ++row[0];
        for (int j = 0; j < int(b.size()); ++j) {
            const int old = row[j + 1];
            if (Edit) row[j + 1] = std::min(1 + std::min(row[j], old), diag + (x != b[j]));
            else row[j + 1] = x == b[j] ? diag + 1 : std::max(row[j], old);
            diag = old;
        }
    }
    return row.back();
}
} // namespace

int main() {
    const auto a = word(6000, 8), b = word(6000, 8);
    measure("LCS scalar 6000", [&] { return naive<false>(a, b); });
    measure("LCS bits 6000", [&] { return lcs_length(a, b); });
    measure("LCS trace 6000", [&] { return lcs_indices(a, b).size(); });
    measure("edit scalar 6000", [&] { return naive<true>(a, b); });
    measure("edit bits 6000", [&] { return edit_distance(a, b); });
    measure("edit trace 6000", [&] { return edit_script(a, b).size(); });
    const auto s = word(500000, 4);
    auto t = s;
    for (int i = 0; i < 20; ++i) t[i * 25123] = 'x';
    measure("edit bounded 500000", [&] { return edit_distance_bounded(s, t, 20); });
    measure("Manacher 500000", [&] { return Manacher(s).count(); });
    std::vector<std::string> dict;
    for (int i = 0; i < 30000; ++i) dict.push_back(word(10, 26));
    measure("Trie 30000 x 10", [&] {
        long long ans = 0;
        Trie<> tr(300000);
        for (const auto& x : dict) {
            ans += tr.lcp_sum(x);
            tr.insert(x);
        }
        for (const auto& x : dict) tr.erase(x);
        return ans + tr.size();
    });
    std::vector<unsigned long long> values(200000);
    for (auto& x : values) x = engine() >> 4;
    measure("XOR insert + kth 200000", [&] {
        XorBasis<> basis(values);
        unsigned long long ans = 0;
        for (auto x : values) ans ^= basis.kth_smallest(x);
        return ans;
    });
    measure("XOR shifted + kth 200000", [&] {
        XorBasis<> basis;
        for (auto x : values) basis.insert(x << 3);
        unsigned long long ans = 0;
        for (auto x : values) ans ^= basis.kth_smallest(x, 3);
        return ans;
    });
}
