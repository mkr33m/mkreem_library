#include "String/DynamicAhoCorasick.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {
void check(bool ok) {
    if (!ok) std::abort();
}

void boundaries() {
    DynamicAhoCorasick<2, 'a'> dict;
    check(!dict.contains("") && !dict.erase(-1) && !dict.erase(0));
    check(dict.add("") == 0 && dict.add("aa") == 1 && dict.add("aa") == 2);
    try {
        dict.add("ab#");
        check(false);
    } catch (const std::out_of_range&) {}
    check(dict.size() == 3 && dict.count("aaa#aa") == 13);
    check(dict.erase(1) && !dict.erase(1));
    dict.compact();
    check(dict.add("") == 3 && dict.count("") == 2 && dict.count("aaa") == 10);
    check(dict.erase(0) && dict.erase(2) && dict.erase(3));
    dict.compact();
    check(!dict.contains("aa") && dict.add("b") == 4);

    // 同じ長い語をまとめても Trie の頂点数は増えない。
    const std::string word(1023, 'a');
    for (int i = 0; i < 256; ++i) check(dict.add(word) == i + 5);
    for (int i = 0; i < 128; ++i) check(dict.erase(i + 5));
    check(dict.count(word + "a") == 256);
    dict.compact();
    check(dict.count(word) == 128 && dict.is_active(260));
}

std::string generate(std::mt19937& rng, int len, int sigma) {
    std::string s(len, 'a');
    for (char& c : s) c += rng() % sigma;
    return s;
}

template<int Sigma>
void differential() {
    std::mt19937 rng(1739);
    DynamicAhoCorasick<Sigma, 'a'> dict;
    std::vector<std::string> patterns;
    std::vector<bool> live;
    for (int i = 0; i < 1500; ++i) {
        const int n = int(patterns.size());
        if (!n || rng() % 3 != 0) {
            const auto s = n && rng() % 4 == 0 ? patterns[rng() % n]
                                               : generate(rng, rng() % 33, Sigma);
            check(dict.add(s) == n);
            patterns.push_back(s);
            live.push_back(true);
        } else {
            const int id = int(rng() % (n + 2)) - 1;
            check(dict.erase(id) == (0 <= id && id < n && live[id]));
            if (0 <= id && id < n) live[id] = false;
            check(!dict.is_active(id));
        }
        if (i % 127 == 0) dict.compact();
        auto text = generate(rng, rng() % 65, Sigma);
        if (i % 3 == 0) text += '#' + patterns[rng() % patterns.size()];
        long long total = 0;
        for (std::size_t j = 0; j < patterns.size(); ++j) if (live[j]) {
            for (std::size_t p = 0; (p = text.find(patterns[j], p)) != std::string::npos; ++p)
                ++total;
        }
        check(dict.size() == std::count(live.begin(), live.end(), true));
        check(dict.count(text) == total && dict.contains(text) == (total != 0));
    }
}

// g++ -I. -std=c++17 -O3 -DNDEBUG tests/perf_DynamicAhoCorasick.cpp
// --bench では入力生成を除いて追加・削除と短い本文の検索を混ぜる。
template<int Sigma>
void bench(const char* name, int prefix) {
    std::mt19937 rng(8511);
    constexpr int n = 12000;
    std::vector<std::string> words, texts;
    for (int i = 0; i < n; ++i) {
        words.push_back(std::string(prefix, 'a') + generate(rng, 4 + rng() % 13, Sigma));
        if (i % 3 == 0) texts.push_back(generate(rng, 48, Sigma) + words.back());
    }
    DynamicAhoCorasick<Sigma, 'a'> dict;
    long long checksum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < n; ++i) {
        dict.add(words[i]);
        if (i % 2) dict.erase(i / 2);
        if (i % 3 == 0) checksum += dict.count(texts[i / 3]);
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;
    std::cout << name << ' ' << std::chrono::duration<double, std::milli>(elapsed).count()
              << " ms " << checksum << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--bench") {
        bench<26>("lowercase", 0);
        bench<2>("binary", 0);
        bench<26>("shared-prefix", 24);
    } else {
        boundaries();
        differential<2>();
        differential<26>();
    }
}
