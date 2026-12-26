// g++ -std=c++17 -O3 -DNDEBUG tests/perf_GeneralizedSuffixArray.cpp -o gsa
// ./gsa          小さい入力で愚直解と照合
// ./gsa --bench  構築、初回の最長共通部分文字列、同じ索引での反復を分けて計測
#include "../String/GeneralizedSuffixArray.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using Strings = std::vector<std::string>;

std::string naive(const Strings& strings) {
    if (strings.empty()) return {};
    const auto& s = *std::min_element(strings.begin(), strings.end(), [](const auto& a, const auto& b) {
        return a.size() < b.size();
    });
    std::string best;
    for (std::size_t i = 0; i < s.size(); ++i) {
        for (std::size_t len = 1; i + len <= s.size(); ++len) {
            const auto part = s.substr(i, len);
            if (len < best.size() || (len == best.size() && part >= best)) continue;
            auto contains = [&](const auto& t) { return t.find(part) != std::string::npos; };
            if (std::all_of(strings.begin(), strings.end(), contains)) best = part;
        }
    }
    return best;
}

void check(const Strings& strings) {
    const auto best = naive(strings);
    const GeneralizedSuffixArray sa(strings);
    auto verify = [&](const std::vector<int>& starts, int len) {
        if (len != int(best.size()) || starts.size() != strings.size())
            throw std::logic_error("wrong length or number of positions");
        for (int a = 0; a < int(strings.size()); ++a) {
            if (starts[a] < 0 || starts[a] + len > int(strings[a].size()) ||
                (!len && starts[a]) || strings[a].compare(starts[a], len, best) != 0)
                throw std::logic_error("wrong occurrence or tie break");
        }
    };
    for (int rep = 0; rep < 2; ++rep) {
        const auto [starts, len] = sa.longest_common_substring();
        verify(starts, len);
    }
    if (strings.size() == 2) {
        const auto [x, y, len] = longest_common_substring(strings[0], strings[1]);
        verify({x, y}, len);
    }
}

void regression() {
    check({});
    check({""});
    check({"banana"});
    check({"a", ""});
    check({"ab", "ba"});
    check({"a", "bbb", "a"});
    check({"xxabyycd", "cdab", "zzcdzzab"});
    check({"aaaaaa", "aaa", "aaaba", "aaa"});
    // 左端と右端の列の間に、LCP が単調増加する長い区間を挟む。
    check({"a", std::string(5000, 'a'), "ab"});
    check({std::string(5000, 'a') + "b", "baaaaa", "aaab", "aaaaab"});
    check({std::string("\xff\0\x80", 3), std::string("\x80\0\xff", 3)});
    check(Strings(300, "aba"));
    std::mt19937 rng(314159);
    for (int trial = 0; trial < 4000; ++trial) {
        Strings strings(2 + rng() % 9);
        const unsigned alphabet = 1 + rng() % 6;
        for (auto& s : strings) {
            s.resize(1 + rng() % 32);
            for (char& c : s)
                c = trial % 2 && rng() % 8 ? '\0' : char(51 * (rng() % alphabet));
        }
        check(strings);
    }
}

Strings input(int count, bool skewed) {
    std::mt19937 rng(271828);
    Strings strings(count, std::string(262144 / count, ' '));
    for (auto& s : strings)
        for (char& c : s)
            c = skewed && rng() % 8 ? 'a' : char('a' + rng() % 26);
    return strings;
}

void benchmark(int count, bool skewed) {
    using Clock = std::chrono::steady_clock;
    using Ms = std::chrono::duration<double, std::milli>;
    const auto strings = input(count, skewed);
    const auto t0 = Clock::now();
    const GeneralizedSuffixArray sa(strings);
    const auto t1 = Clock::now();
    std::uint64_t sum = 0;
    auto query = [&]() {
        const auto [starts, len] = sa.longest_common_substring();
        sum = sum * 31 + len;
        for (int i : starts) sum = sum * 31 + i;
    };
    query();
    const auto t2 = Clock::now();
    constexpr int repeat = 5;
    for (int i = 0; i < repeat; ++i) query();
    const auto t3 = Clock::now();
    std::cout << (skewed ? "skewed" : "uniform") << " count=" << count
              << " build_ms=" << Ms(t1 - t0).count() << " first_ms=" << Ms(t2 - t1).count()
              << " repeat_ms_per_call=" << Ms(t3 - t2).count() / repeat
              << " checksum=" << sum << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        regression();
    } else if (argc == 2 && std::string(argv[1]) == "--bench") {
        for (int count : {2, 8, 64})
            for (bool skewed : {false, true}) benchmark(count, skewed);
    } else {
        return 1;
    }
    return 0;
}
