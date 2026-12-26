// g++ -std=c++17 -O3 -DNDEBUG tests/perf_KMPAutomaton.cpp -o kmp
// ./kmp                              愚直解と比較
// ./kmp --bench 2 periodic 1000000   コンストラクタ全体
// ./kmp --parts 2 periodic 1000000   従来の MP 表と行構築を別々に計測
#include "../String/KMPAutomaton.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <climits>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void check(bool ok) {
    if (!ok) throw std::logic_error("KMPAutomaton mismatch");
}

// 接頭辞に 1 文字加えた列の末尾を、長い接頭辞から順に直接照合する。
template<int Sigma>
void compare(const std::string& p) {
    const int n = int(p.size());
    KMPAutomaton<Sigma> aut(p);
    check(aut.size() == n + 1);
    for (int i = 0; i <= n; ++i) {
        check(aut.is_accept(i) == (i == n));
        check(aut.step(i, -1) == 0 && aut.step(i, Sigma) == 0);
        std::string s = p.substr(0, i);
        s.push_back(0);
        for (int c = 0; c < Sigma; ++c) {
            s.back() = char(c);
            int k = std::min(n, i + 1);
            while (s.compare(s.size() - k, k, p, 0, k) != 0) --k;
            check(aut.to(i, c) == k && aut.step(i, char(c)) == k);
        }
    }
}

void regression() {
    std::mt19937 rng(1977);
    for (int n = 0; n <= 32; ++n) {
        compare<1>(std::string(n, 0));
        for (int t = 0; t < 8; ++t) {
            std::string s(n, 0);
            for (char& c : s) c = char(rng() % 2);
            compare<2>(s);
            for (char& c : s) c = char(rng() % 26);
            compare<26>(s);
            for (char& c : s) c = char(rng() % 256);
            compare<256>(s);
        }
    }
    const char raw[] = {'a', 'b', 'a'};
    KMPAutomaton<2, 'a'> aut(raw);
    check(aut.size() == 4 && aut.step(3, 'b') == 2 && aut.step(2, 'a') == 3);
    check(KMPAutomaton<2, 'a'>("a\0z").size() == 2);
    const int a[] = {-2, -1, -2};
    KMPAutomaton<2, -2> neg(a);
    check(neg.step(3, -1) == 2 && neg.step(3, UINT64_MAX) == 0);
    for (int bad : {-3, 0}) {
        try {
            KMPAutomaton<2, -2> invalid(std::vector<int>{-2, -1, bad});
            check(false);
        } catch (const std::out_of_range&) {}
    }
    struct TooLong {
        int size() const { return INT_MAX; }
        int operator[](int) const { return 0; }
    };
    try {
        KMPAutomaton<2> invalid(TooLong{});
        check(false);
    } catch (const std::length_error&) {}
}

template<int Sigma>
void benchmark(bool parts, const std::string& shape, int n) {
    std::mt19937 rng(1977);
    std::string p(n, 0);
    if (shape == "random" || shape == "periodic") {
        for (int i = 0; i < n; ++i)
            p[i] = shape == "periodic" && i >= 4093 ? p[i - 4093] : char(rng() % Sigma);
    } else if (shape != "unary") {
        throw std::invalid_argument("expected random, periodic or unary");
    }
    using Clock = std::chrono::steady_clock;
    using Ms = std::chrono::duration<double, std::milli>;
    auto checksum = [&](auto get) {
        std::uint64_t sum = 0;
        for (int i = 0; i <= n; ++i)
            for (int c = 0; c < Sigma; ++c) sum = sum * 31 + get(i, c);
        return sum;
    };
    std::cout << "sigma=" << Sigma << " shape=" << shape << " n=" << n;
    if (parts) {
        auto t0 = Clock::now();
        const auto fail = MP(p);
        auto t1 = Clock::now();
        std::vector<std::array<int, Sigma>> rows;
        rows.reserve(fail.size());
        rows.emplace_back();
        for (int i = 0; i < n; ++i) {
            const int c = static_cast<unsigned char>(p[i]);
            if (c >= Sigma) throw std::out_of_range("symbol");
            rows[i][c] = i + 1;
            rows.push_back(rows[fail[i + 1]]);
        }
        auto t2 = Clock::now();
        std::cout << " mp_ms=" << Ms(t1 - t0).count() << " rows_ms=" << Ms(t2 - t1).count()
                  << " checksum=" << checksum([&](int i, int c) { return rows[i][c]; }) << '\n';
    } else {
        auto t0 = Clock::now();
        KMPAutomaton<Sigma> aut(p);
        auto t1 = Clock::now();
        std::cout << " build_ms=" << Ms(t1 - t0).count()
                  << " checksum=" << checksum([&](int i, int c) { return aut.to(i, c); }) << '\n';
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        regression();
        return 0;
    }
    if (argc != 5) return 1;
    const bool parts = std::string(argv[1]) == "--parts";
    if (!parts && std::string(argv[1]) != "--bench") return 1;
    const int n = std::stoi(argv[4]);
    if (n < 0 || n == INT_MAX) return 1;
    switch (std::stoi(argv[2])) {
        case 2: benchmark<2>(parts, argv[3], n); break;
        case 26: benchmark<26>(parts, argv[3], n); break;
        case 256: benchmark<256>(parts, argv[3], n); break;
        default: return 1;
    }
}
