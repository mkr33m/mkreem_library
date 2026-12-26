// g++ -std=c++17 -O3 -DNDEBUG tests/perf_WeightedAhoCorasick.cpp -o weighted
// 引数なしで愚直比較。--ops は更新回数、--bench は同じ種の入力での時間を出力する。
#include "../String/WeightedAhoCorasick.hpp"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace {
void check(bool ok) {
    if (!ok) throw std::logic_error("WeightedAhoCorasick mismatch");
}

bool suffix(const std::string& text, std::size_t r, const std::string& pattern) {
    return pattern.size() <= r && text.compare(r - pattern.size(), pattern.size(), pattern) == 0;
}

void boundaries() {
    WeightedAhoCorasick<2, 'a'> empty;
    empty.build();
    check(empty.count("ab!") == 0);

    // 2 冪前後の状態数で全頂点を一つずつ有効化し、全状態の値を検査する。
    for (int n : {1, 2, 3, 4, 5, 7, 8, 9, 31, 32, 33, 127, 128, 129, 255, 256, 257}) {
        WeightedAhoCorasick<2, 'a'> d;
        std::vector<std::string> p(n);
        for (int i = 0; i < n; ++i) {
            if (i) p[i] = p[(i - 1) / 2] + (i % 2 ? 'a' : 'b');
            d.add(p[i], -7);
            d.disable(i);
        }
        d.build();
        check(d.automaton().size() == n);
        for (int i = 0; i < n; ++i) {
            d.enable(i);
            for (int j = 0; j < n; ++j)
                check(d.score(d.automaton().getID(j)) == (suffix(p[j], p[j].size(), p[i]) ? -7 : 0));
            d.disable(i);
        }
        check(d.count("abba") == 0);
    }
}

template<class T>
void extremes() {
    const T lo = std::numeric_limits<T>::min(), hi = std::numeric_limits<T>::max();
    WeightedAhoCorasick<2, 'a', T> d;
    d.add("a", lo);
    d.add("a", hi);
    d.add("aa", 0);
    d.add("ba", 0);
    d.build();
    check(d.count("ba") == T(lo + hi));
    d.disable(1);
    check(d.count("ab") == lo);
    d.set_weight(0, hi);
    check(d.count("ba") == hi);
    d.set_weight(0, lo);
    d.enable(1);
    check(d.count("ab") == T(lo + hi));
}

void random_updates() {
    std::mt19937 rng(74253);
    for (int trial = 0; trial < 100; ++trial) {
        WeightedAhoCorasick<3, 'a'> d;
        const int n = 1 + rng() % 50;
        std::vector<std::string> p(n);
        std::vector<int> weight(n);
        std::vector<bool> active(n);
        for (int i = 0; i < n; ++i) {
            p[i].resize(rng() % 10);
            for (char& c : p[i]) c = char('a' + rng() % 3);
            check(d.add(p[i]) == i);
            d.set_weight(i, weight[i] = int(rng() % 21) - 10);
            active[i] = rng() % 2;
            d.set_enabled(i, active[i]);
        }
        d.build();
        for (int it = 0; it < 100; ++it) {
            const int i = rng() % n, x = int(rng() % 21) - 10;
            switch (rng() % 3) {
            case 0:
                d.add_weight(i, x);
                weight[i] += x;
                break;
            case 1:
                d.set_weight(i, weight[i] = x);
                break;
            default:
                active[i] = rng() % 2;
                d.set_enabled(i, active[i]);
            }
            std::string s(rng() % 32, 'a');
            for (char& c : s) c += rng() % 4; // 'd' は範囲外
            int v = 0, total = 0;
            for (std::size_t r = 0; r <= s.size(); ++r) {
                if (r) v = d.automaton().step(v, s[r - 1]);
                int expected = 0;
                for (int j = 0; j < n; ++j)
                    if (active[j] && suffix(s, r, p[j])) expected += weight[j];
                check(d.score(v) == expected);
                total += expected;
            }
            check(d.count(s) == total);
        }
    }
}

// build と重み変更に限って += の回数を数える。照会の加算は含めない。
struct Counted {
    static inline std::uint64_t adds;
    std::uint64_t value;
    Counted(std::uint64_t x = 0) : value(x) {}
    Counted& operator+=(Counted x) {
        ++adds;
        value += x.value;
        return *this;
    }
    friend Counted operator-(Counted x, Counted y) { return x.value - y.value; }
};

template<int Sigma, class T>
void workload() {
    constexpr int n = 30000, q = 300000;
    std::mt19937 rng(92701);
    WeightedAhoCorasick<Sigma, 'a', T> d;
    d.reserve_nodes(1 + 12 * n);
    for (int i = 0; i < n; ++i) {
        std::string p(1 + rng() % 12, 'a');
        for (char& c : p) c += rng() % Sigma;
        d.add(p, 1 + i % 17);
    }
    std::vector<int> ids(q);
    for (int& id : ids) id = rng() % n;
    std::cout << "alphabet=" << Sigma << " states=" << d.automaton().size();
    auto update = [&] {
        for (int i = 0; i < q; ++i) d.set_weight(ids[i], i + 20);
    };
    auto mixed = [&] {
        std::uint64_t sum = 0;
        for (int id : ids) {
            d.disable(id);
            const auto score = d.score(d.automaton().getID(id));
            if constexpr (std::is_same_v<T, Counted>) sum += score.value;
            else sum += score;
            d.enable(id);
        }
        return sum;
    };
    if constexpr (std::is_same_v<T, Counted>) {
        Counted::adds = 0;
        d.build();
        std::cout << " build_adds=" << Counted::adds;
        Counted::adds = 0;
        update();
        std::cout << " update_adds=" << Counted::adds << " checksum=" << mixed() << '\n';
    } else {
        using Clock = std::chrono::steady_clock;
        using Ms = std::chrono::duration<double, std::milli>;
        const auto start = Clock::now();
        d.build();
        const auto built = Clock::now();
        update();
        const auto updated = Clock::now();
        const auto sum = mixed();
        const auto done = Clock::now();
        std::cout << " build_ms=" << Ms(built - start).count()
                  << " update_ms=" << Ms(updated - built).count()
                  << " mixed_ms=" << Ms(done - updated).count() << " checksum=" << sum << '\n';
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        boundaries();
        extremes<signed char>();
        extremes<long long>();
        extremes<unsigned long long>();
        random_updates();
    } else if (argc == 2 && std::string(argv[1]) == "--ops") {
        workload<26, Counted>();
        workload<4, Counted>();
    } else if (argc == 2 && std::string(argv[1]) == "--bench") {
        workload<26, long long>();
        workload<4, long long>();
    } else {
        return 1;
    }
}
