#include "String/OnlineMP.hpp"
#include "String/RollbackMP.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

template<class MPType, class S>
void check(const MPType& mp, const S& s) {
    const int n = int(s.size());
    std::vector<int> fail(n + 1);
    fail[0] = -1;
    int count = 0;
    for (int i = 1; i <= n; ++i) {
        for (int k = 1; k < i; ++k) {
            if (std::equal(s.begin(), s.begin() + k, s.begin() + (i - k))) {
                fail[i] = k;
                if (i == n) ++count;
            }
        }
    }
    int period = n, repeat = n ? 1 : 0;
    for (int p = 1; p <= n; ++p) {
        bool ok = true;
        for (int i = p; i < n; ++i) if (s[i] != s[i % p]) ok = false;
        if (ok) {
            period = std::min(period, p);
            if (n % p == 0) repeat = std::max(repeat, n / p);
        }
    }
    assert(mp.size() == n && mp.empty() == (n == 0));
    assert(mp.fail() == fail);
    assert(mp.longest_border() == (n ? fail[n] : 0));
    assert(mp.border_count() == count && mp.min_period() == period);
    assert(mp.repeat_count() == repeat && mp.is_primitive() == (repeat == 1));
}

template<class Error, class F>
void must_throw(F f) {
    try {
        f();
        assert(false);
    } catch (const Error&) {}
}

int main() {
    OnlineMP a("ababa");
    static_assert(std::is_same_v<decltype(a), OnlineMP<char>>);
    static_assert(std::is_same_v<decltype(a.fail()), const std::vector<int>&>);
    check(a, std::string("ababa"));
    assert(a.push_back('b') == 4);
    a.append("ab");
    check(a, std::string("abababab"));
    a.clear();
    check(a, std::string());
    const char* ptr = "abba";
    const char raw[] = {'a', 'b'};
    a.append(ptr);
    a.append(raw);
    check(a, std::string("abbaab"));
    must_throw<std::length_error>([&] { a.reserve(-1); });
    check(a, std::string("abbaab"));

    const std::vector<long long> values = {LLONG_MIN, LLONG_MAX, LLONG_MIN, 0, LLONG_MIN};
    OnlineMP numbers(values);
    static_assert(std::is_same_v<decltype(numbers), OnlineMP<long long>>);
    check(numbers, values);
    const int ints[] = {1, 2, 1, 2, 1};
    OnlineMP ints_mp(ints);
    static_assert(std::is_same_v<decltype(ints_mp), OnlineMP<int>>);
    check(ints_mp, std::vector<int>{1, 2, 1, 2, 1});

    std::string bytes = {char(255), char(128), char(0), char(255), char(128)};
    OnlineMP bytes_mp{std::string_view(bytes)};
    RollbackMP<256> bytes_rb(bytes);
    check(bytes_mp, bytes);
    check(bytes_rb, bytes);
    must_throw<std::out_of_range>([&] { bytes_rb.push_back(256); });
    must_throw<std::out_of_range>([&] { bytes_rb.push_back(-1); });
    check(bytes_rb, bytes);
    RollbackMP<5, -2, int> signed_rb(std::array<int, 5>{-2, 1, 0, -2, 1});
    must_throw<std::out_of_range>([&] { signed_rb.push_back(UINT64_MAX); });
    must_throw<std::out_of_range>([&] { signed_rb.push_back(LLONG_MIN); });
    must_throw<std::out_of_range>([&] { signed_rb.push_back(-3); });
    must_throw<std::out_of_range>([&] { signed_rb.push_back(3); });
    check(signed_rb, std::vector<int>{-2, 1, 0, -2, 1});

    RollbackMP<2, 'a'> binary;
    must_throw<std::out_of_range>([&] { binary.pop_back(); });
    must_throw<std::out_of_range>([&] { binary.rollback(-1); });
    must_throw<std::length_error>([&] { binary.reserve(INT_MAX); });
    binary.append("abab");
    const int mark = binary.snapshot();
    binary.append("aba");
    check(binary, std::string("abababa"));
    binary.rollback(mark);
    must_throw<std::out_of_range>([&] { binary.rollback(mark + 1); });
    binary.append("bab");
    check(binary, std::string("ababbab"));
    binary.clear();
    check(binary, std::string());

    // 全二進列で、各接頭辞への追加と各枝の切り替えを検査。
    for (int mask = 0; mask < (1 << 10); ++mask) {
        std::string s;
        a.clear();
        for (int i = 0; i < 10; ++i) {
            char c = char('a' + ((mask >> i) & 1));
            s += c;
            const int j = a.push_back(c);
            const int k = binary.push_back(c);
            assert(j == k && j == a.longest_border());
            check(a, s);
            check(binary, s);
        }
        binary.rollback(0);
    }

    std::mt19937 rng(20261223);
    std::vector<int> v;
    signed_rb.clear();
    for (int step = 0; step < 12000; ++step) {
        if (v.size() >= 48 || rng() % 7 == 0) {
            const int k = int(rng() % (v.size() + 1));
            signed_rb.rollback(k);
            v.resize(k);
        } else if (!v.empty() && rng() % 4 == 0) {
            signed_rb.pop_back();
            v.pop_back();
        } else {
            std::array<int, 3> block{};
            for (int& x : block) x = int(rng() % 5) - 2;
            signed_rb.append(block.begin(), block.end());
            v.insert(v.end(), block.begin(), block.end());
        }
        assert(signed_rb.snapshot() == int(v.size()));
        check(signed_rb, v);
    }

    // 通常の失敗表だけで巻き戻す実装では、毎回長さ n の失敗リンクをたどる。
    constexpr int n = 100000;
    binary.reserve(n + 1);
    binary.append(std::string(n, 'a'));
    for (int i = 0; i < n; ++i) {
        const int j = binary.push_back('b');
        assert(j == 0 && binary.min_period() == n + 1);
        binary.pop_back();
        assert(binary.border_count() == n - 1 && binary.repeat_count() == n);
    }
}
