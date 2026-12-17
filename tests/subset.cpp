#include "../Others/macros.hpp"
#include "../Others/macros.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>

#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::cerr << "check failed on line " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; \
    std::abort(); \
} } while (false)

namespace {
constexpr bool compile_time_test() {
    ll a = 0, b = 0, c = 0, d = 0;
    for_subset(s, 5) a = 10 * a + s;
    for_nonempty_subset(s, 5) b = 10 * b + s;
    for_proper_subset(s, 5) c = 10 * c + s;
    for_each_subset(5, [&](ll s) { d = 10 * d + s; });
    return a == 5410 && b == 541 && c == 410 && d == a;
}
static_assert(compile_time_test());

struct CheckOrder {
    const std::vector<ll>& expected;
    size_t index = 0;
    explicit CheckOrder(const std::vector<ll>& v) : expected(v) {}
    CheckOrder(const CheckOrder&) = delete;
    void operator()(ll s) & {
        CHECK(index < expected.size() && s == expected[index]);
        ++index;
    }
};

template <int Unroll>
void check_callback(ll mask, const std::vector<ll>& expected) {
    CheckOrder f(expected);
    for_each_subset<Unroll>(mask, f);
    CHECK(f.index == expected.size());
}

void check(ll mask, const std::vector<ll>& expected) {
    int calls = 0;
    const auto get = [&]() { ++calls; return mask; };
    CheckOrder a(expected), b(expected), c(expected), d(expected);
    for_subset(s, get()) a(s);
    CHECK(calls == 1 && a.index == expected.size());
    for_nonempty_subset(s, get()) b(s);
    CHECK(calls == 2 && b.index + 1 == expected.size());
    c.index = 1;
    for_proper_subset(s, get()) c(s);
    CHECK(calls == 3 && c.index == expected.size());
    for_each_subset(get(), d);
    CHECK(calls == 4 && d.index == expected.size());
    check_callback<1>(mask, expected);
    check_callback<2>(mask, expected);
    check_callback<8>(mask, expected);
    check_callback<16>(mask, expected);
    check_callback<32>(mask, expected);
}

void check_control_flow() {
    int count = 0;
    for_subset(s, LLONG_MAX) {
        CHECK(s == LLONG_MAX - count);
        if (++count == 10) break;
    }
    CHECK(count == 10);
    for_proper_subset(s, LLONG_MAX) {
        CHECK(s == LLONG_MAX - 1);
        break;
    }
    for_nonempty_subset(s, LLONG_MAX) {
        CHECK(s == LLONG_MAX);
        break;
    }
    ll mask = 5, sum = 0;
    for_subset(s, mask) {
        mask = 0;
        if (s == 4 || s == 0) continue;
        sum += s;
    }
    CHECK(sum == 6);
    int pairs = 0;
    for_subset(s, 0b1011) {
        for_subset(t, s) {
            CHECK((s & t) == t);
            ++pairs;
        }
    }
    CHECK(pairs == 27);
    int visited = 0;
    for_nonempty_subset(s, 7) {
        if (s > 4) continue;
        ++visited;
        if (s == 3) break;
    }
    CHECK(visited == 2);
    for_proper_subset(s, 7) {
        if (s % 2 == 0) continue;
        ++visited;
    }
    CHECK(visited == 5);
    for (ll m : {LLONG_MAX, LLONG_MAX - 2}) {
        int seen = 0;
        try {
            for_each_subset(m, [&](ll s) {
                CHECK(s == m - (seen / 2) * (m == LLONG_MAX ? 2 : 4) - (seen % 2));
                if (++seen == 17) throw seen;
            });
        } catch (int n) {
            CHECK(n == 17);
        }
        CHECK(seen == 17);
    }
}
} // namespace

int main() {
    check_control_flow();
    for (int mask = 0; mask < (1 << 12); ++mask) {
        std::vector<ll> expected;
        for (int x = mask; x >= 0; --x)
            if ((x & mask) == x) expected.push_back(x);
        check(mask, expected);
    }
    std::mt19937_64 rng(269);
    for (int i = 0; i < 3000; ++i) {
        ll mask = 1LL << 62;
        for (int j = 0; j < i % 13; ++j) mask |= 1LL << (rng() % 63);
        // ビットを下位から追加して独立に昇順の正解列を構築する。
        std::vector<ll> expected{0};
        for (int j = 0; j < 63; ++j) if (mask & (1LL << j)) {
            const size_t n = expected.size();
            for (size_t k = 0; k < n; ++k) expected.push_back(expected[k] | (1LL << j));
        }
        std::reverse(expected.begin(), expected.end());
        check(mask, expected);
    }
    std::cout << "subset enumeration checks passed\n";
}
