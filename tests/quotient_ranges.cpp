#include "../Math/quotient_range.hpp"
#include <cstdlib>
#include <iostream>
#include <random>

namespace {
using I = long long;
using W = __int128_t;
using Triple = std::array<I, 3>;
#define CHECK(...) do { if (!(__VA_ARGS__)) { std::cerr << __LINE__ << '\n'; std::abort(); } } while (false)

template<class View>
void compare(const View& v, const std::vector<typename View::iterator::value_type>& expected) {
    using Row = typename View::iterator::value_type;
    auto backwards = v.reversed();
    CHECK(std::vector<Row>(v.begin(), v.end()) == expected);
    CHECK(std::vector<Row>(backwards.begin(), backwards.end()) ==
          std::vector<Row>(expected.rbegin(), expected.rend()));
}

void single(I n, I l, I r, bool up) {
    auto v = up ? ceil_ranges(n, l, r) : floor_ranges(n, l, r);
    std::vector<Triple> got;
    I i = l;
    for (const auto& b : v) {
        CHECK(b.l == i && b.r > i && b.r <= r && b.size() == b.r - i);
        CHECK(got.empty() || got.back()[0] > b.q);
        W sum = 0, rem = 0, sq = 0;
        for (; i < b.r; ++i) {
            CHECK(b.q == n / i + (up && n % i != 0));
            sum += i;
            rem += n % i;
            if (i <= 10000000000LL) sq += W(i) * i;
        }
        CHECK(b.sum_i() == sum && b.sum_mod(n) == rem);
        if (b.r <= 10000000000LL) CHECK(b.sum_i2() == sq);
        got.push_back({b.q, b.l, b.r});
    }
    CHECK(i == r);
    for (auto [q, a, b] : v.reversed()) {
        CHECK(!got.empty() && got.back() == Triple{q, a, b});
        got.pop_back();
    }
    CHECK(got.empty());
}

void joint(I a, I b, I c, I l, I r) {
    using Row = std::array<I, 5>;
    std::vector<Row> want;
    std::vector<std::array<I, 4>> two;
    for (I i = l; i < r; ++i) {
        const I x = a / i, y = b / i + (b % i != 0), z = c / i;
        if (want.empty() || want.back()[0] != x || want.back()[1] != y || want.back()[2] != z)
            want.push_back({x, y, z, i, i});
        if (two.empty() || two.back()[0] != x || two.back()[1] != y)
            two.push_back({x, y, i, i});
        want.back()[4] = two.back()[3] = i + 1;
    }
    compare(joint_quotient_ranges(std::array{floor_term(a), ceil_term(b), floor_term(c)}, l, r), want);
    compare(joint_quotient_ranges(a, ceil_term(b), l, r), two);
}

void events(I a, I b, I c, I l, I r) {
    const std::array values{a, b, c};
    std::vector<W> delta(r - l + 1);
    for_each_quotient_event(values, l, r, [&](I i, I d) { delta.at(i - l) += d; });
    std::vector<std::pair<I, W>> want;
    W prev = 0;
    for (I i = l; ; ++i) {
        W sum = i == r ? 0 : W(a / i) + b / i + c / i;
        CHECK(delta[i - l] == sum - prev);
        if (prev != sum) want.emplace_back(i, sum - prev);
        prev = sum;
        if (i == r) break;
    }
    CHECK(quotient_events(values, l, r) == want);
}
} // namespace

int main() {
    for (I n = 0; n <= 500; ++n) {
        single(n, 1, n + 1, false);
        single(n, 1, n + 3, true);
        auto v = QuotientRange(n);
        CHECK(std::distance(v.begin(), v.end()) == quotient_count(n));
    }
    for (I a = 1; a <= 50; ++a) for (I b = a; b <= 50; ++b) {
        I next = 1;
        std::vector<Triple> want;
        for (auto [cnt, l, r] : multiple_count_ranges(a, b)) {
            CHECK(next == l && l < r);
            for (; next < r; ++next) {
                I slow = 0;
                for (I x = a; x <= b; ++x) slow += x % next == 0;
                CHECK(slow == cnt);
            }
            want.push_back({cnt, l, r});
        }
        CHECK(next == b + 1);
        compare(multiple_count_ranges(a, b, 1, b + 1), want);
    }
    std::mt19937_64 rng(1739);
    for (int j = 0; j < 10000; ++j) {
        I a = rng() % 3000, b = rng() % 3000, c = rng() % 3000;
        I l = 1 + rng() % 90, len = rng() % 100;
        if (j % 3 == 0) {
            a = LLONG_MAX - rng() % 500;
            b = rng() & LLONG_MAX;
            if (j % 2 == 0) l = 3037000450 + rng() % 100;
        }
        single(a, l, l + len, false);
        single(b, l, l + len, true);
        joint(a, b, c, l, l + len);
        events(a, b, c, l, l + len);
    }
    for (I i : {1LL, 3037000498LL, LLONG_MAX - 100}) {
        single(LLONG_MAX, i, i + 100, false);
        single(LLONG_MAX, i, i + 100, true);
        joint(LLONG_MAX, 0, 1, i, i + 100);
        events(LLONG_MAX, LLONG_MAX, LLONG_MAX, i, i + 100);
    }
    for (I n : {(1LL << 52) - 1, 1LL << 52, (1LL << 52) + 1}) {
        for (I i : {1LL, (1LL << 26) - 50, n / 3 - 50, n - 50}) {
            single(n, i, i + 100, false);
            single(n, i, i + 100, true);
            joint(n, n + 1, n - 1, i, i + 100);
        }
    }
    CHECK(quotient_events(std::vector<I>{}).empty());
    CHECK(quotient_events(std::array{2, 3}) == quotient_events(std::array{2, 3}, 1, 4));
    compare(joint_quotient_ranges(std::array{3, 1}), {{3, 1, 1, 2}, {1, 0, 2, 4}});
    compare(joint_quotient_ranges(3, 1), {{3, 1, 1, 2}, {1, 0, 2, 4}});
    CHECK(ceil_ranges(0).begin() == ceil_ranges(0).end());
    CHECK(floor_ranges(LLONG_MAX - 1).reversed().begin()->q == 1);
    const I m = LLONG_MAX;
    CHECK(QuotientBlock{1, m - 1, m}.sum_i2() == W(m - 1) * (m - 1));
    bool caught = false;
    try { (void)QuotientBlock{1, m - 3, m}.sum_i2(); }
    catch (const std::overflow_error&) { caught = true; }
    CHECK(caught);
    caught = false;
    try { (void)floor_ranges(m); }
    catch (const std::overflow_error&) { caught = true; }
    CHECK(caught);
}
