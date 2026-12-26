#include "../String/MP.hpp"
#include "../String/OnlineMP.hpp"
#include <chrono>
#include <climits>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void check(const std::string& s) {
    const int n = int(s.size());
    std::vector<int> expected(n);
    for (int i = 0; i < n; ++i)
        while (i + expected[i] < n && s[expected[i]] == s[i + expected[i]]) ++expected[i];
    const auto f = MP(s);
    if (mp_to_z(f) != expected || mp_to_z(OnlineMP(s).fail()) != expected || z_to_mp(expected) != f)
        throw std::runtime_error("MP/Z mismatch");
}

void check_invalid(const std::vector<int>& f) {
    try {
        mp_to_z(f);
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::runtime_error("invalid MP table accepted");
}

std::string periodic(int n, const std::string& pattern) {
    std::string s(n, ' ');
    for (int i = 0; i < n; ++i) s[i] = pattern[i % pattern.size()];
    return s;
}

std::string random_string(std::mt19937& rng, int n, int sigma) {
    std::string s(n, ' ');
    for (char& c : s) c = char(rng() % sigma);
    return s;
}

void test() {
    check_invalid({});
    check_invalid({0});
    check_invalid({-1, 1});
    check_invalid({-1, 0, -1, 0});
    check_invalid({-1, 0, 1, 2, 4});
    check_invalid({-1, 0, 1, INT_MIN});
    check_invalid({-1, 0, INT_MAX, 0});
    auto f = MP(std::string(64, 'a'));
    f[37] = -1;
    check_invalid(f);
    f[37] = 37;
    check_invalid(f);
    for (int n = 0; n <= 12; ++n) {
        for (int mask = 0; mask < (1 << n); ++mask) {
            std::string s(n, 'a');
            for (int i = 0; i < n; ++i) s[i] += (mask >> i) & 1;
            check(s);
        }
    }
    for (int n : {1, 2, 3, 8, 9, 10, 31, 64, 129, 1024, 4097}) {
        for (const char* pattern : {"a", "ab", "abacaba", "aaaab"}) {
            auto s = periodic(n, pattern);
            check(s);
            s[n / 2] = 'x';
            check(s);
        }
    }
    std::mt19937 rng(7103);
    for (int sigma : {2, 3, 4, 26, 256}) {
        for (int i = 0; i < 1000; ++i) check(random_string(rng, rng() % 513, sigma));
    }
}

// Optional smoke benchmark (-O3 -DNDEBUG, --bench). Phase times exclude allocation.
using Clock = std::chrono::steady_clock;
double ms(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

void bench(const char* name, const std::string& s) {
    const auto start = Clock::now();
    const OnlineMP mp(s);
    const auto built = Clock::now();
    const auto& f = mp.fail();
    std::vector<int> z(s.size());
    z[0] = int(s.size());
    const auto ready = Clock::now();
    mp_detail::seed_z(f, z);
    const auto seeded = Clock::now();
    mp_detail::propagate_z(z);
    const auto propagated = Clock::now();
    const auto result = mp_to_z(f);
    const auto converted = Clock::now();
    if (result != z || z_to_mp(result) != f) throw std::runtime_error("benchmark mismatch");
    std::cout << name << " ms: OnlineMP=" << ms(start, built)
              << " seed=" << ms(ready, seeded) << " propagate=" << ms(seeded, propagated)
              << " mp_to_z=" << ms(propagated, converted) << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--bench") {
        constexpr int n = 1 << 20;
        std::mt19937 rng(7103);
        bench("unary", std::string(n, 'a'));
        bench("periodic", periodic(n, "abacaba"));
        bench("binary", random_string(rng, n, 2));
        bench("random4", random_string(rng, n, 4));
        bench("random26", random_string(rng, n, 26));
    } else {
        test();
    }
}
