#include "../Algorithm/convex_search.hpp"
#include "../Algorithm/exponential_search.hpp"
#include "../Algorithm/fibonacci_search.hpp"
#include "../Algorithm/ternary_search.hpp"
#include "../Math/root_finding.hpp"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdint>
#include <random>
#include <set>
#include <vector>

using ll = long long;
using ull = unsigned long long;
constexpr auto right = SearchTie::Right;
constexpr auto left = SearchTie::Left;
constexpr auto le7 = [](int x) { return x <= 7; };
static_assert(bisect_value(0, 10, le7) == 7);
static_assert(bisect_bounds(10, 0, [](int x) { return x >= 8; }).second == 7);
static_assert(last_true(0, 10, le7) == 7);
static_assert(first_false(0, 10, le7) == 8);
static_assert(argmin_int(-7, 8, [](int x) { return x * x; }) == 0);

template<class E = std::invalid_argument, class F>
void expect_error(F f) {
    try { f(); } catch (const E&) { return; }
    assert(false);
}

template<class T>
void extremes() {
    constexpr T lo = std::numeric_limits<T>::lowest(), hi = std::numeric_limits<T>::max();
    auto yes = [](T) { return true; };
    auto no = [](T) { return false; };
    auto identity = [](T x) { return x; };
    assert(last_true(lo, hi, yes) == T(hi - 1));
    assert(!last_true(lo, hi, no));
    assert(first_true(lo, hi, yes) == lo);
    assert(!first_true(lo, hi, no));
    assert(!exponential_search(lo, yes));
    assert(!unbounded_first_true(lo, no));
    assert(!unbounded_last_true(lo, no));
    assert(unbounded_last_true(lo, yes) == hi);
    assert(unbounded_first_true(hi, yes) == hi);
    assert(!exponential_search(hi, no));
    assert(ternary_search<false>(lo, hi, identity).first == hi);
    assert(ternary_search(lo, hi, identity).first == lo);
    assert(ternary_search_int<false>(lo, hi, identity).first == T(hi - 1));
    assert(fibonacci_search<false>(lo, hi, identity).first == T(hi - 1));
    assert(fibonacci_search(lo, hi, identity).first == lo);
    assert(argmax_int(lo, hi, identity) == T(hi - 1));
    assert(argmin_range(lo, hi, yes) == std::make_pair(lo, hi));
    for (T cut : {T(lo + 1), T(1), T(hi - 1), hi}) {
        auto up = [&](T x) { return x >= cut; };
        auto down = [&](T x) { return x < cut; };
        assert(exponential_search(lo, up) == cut);
        assert(exponential_search(lo, down) == cut);
        assert(unbounded_first_true(lo, up) == cut);
        assert(unbounded_last_true(lo, down) == T(cut - 1));
        assert(bisect_bounds(hi, lo, up) == std::make_pair(cut, T(cut - 1)));
        assert(bisect_bounds(lo, hi, down) == std::make_pair(T(cut - 1), cut));
    }
}

void boundaries() {
    extremes<signed char>();
    extremes<unsigned char>();
    extremes<ll>();
    extremes<ull>();
    int ok = 0, ng = 100;
    assert(bisect_value(ok, ng, le7) == 7 && ok == 0 && ng == 100);
    assert(bisect(ok, ng, le7) == 7 && ok == 7 && ng == 8);
    auto never = [](int) { assert(false); return false; };
    assert(bisect_value(2, 2, never) == 2);
    assert(bisect_value(-1, 0, never) == -1);
    assert(!first_true(10, 10, never) && !last_false(10, 10, never));
    expect_error([&] { (void)first_false(4, 3, never); });
    expect_error([&] { (void)exponential_search_bounds(0, never, 0); });

    for (int n = 0; n <= 128; ++n) {
        int l = -n / 2, r = l + n;
        for (int i = l; i <= r; ++i) {
            auto up = [&](int x) { assert(l <= x && x < r); return x >= i; };
            auto down = [&](int x) { return !up(x); };
            std::optional<int> a, b;
            if (i < r) a = i;
            if (l < i) b = i - 1;
            assert(first_true(l, r, up) == a && first_false(l, r, down) == a);
            assert(last_true(l, r, down) == b && last_false(l, r, up) == b);
            auto cond = [&](int x) { return x >= i; };
            auto bounds = exponential_search_bounds(l, cond);
            if (l == i) assert(!bounds);
            else assert(bounds && bounds->first >= i && bounds->second < i);
            assert(unbounded_first_true(l, cond) == i);
            assert(unbounded_last_true(l, [&](int x) { return x <= i; }) == i);
        }
    }
}

void discrete() {
    auto sq = [](int x) { return (x - 1) * (x - 1); };
    assert(ternary_search(0, 2, sq) == std::make_pair(1, 0));
    assert(ternary_search(1, 4, [](int) { return 1; }, right).first == 4);
    assert(ternary_search(2, 2, sq) == std::make_pair(2, 1));
    expect_error([&] { (void)ternary_search_int(0, 0, sq); });
    expect_error([&] { (void)fibonacci_search(4, 3, sq); });
    expect_error([&] { (void)argmin_int(1, 1, sq); });
    struct Cost { int y; };
    auto obj = [&](int x) { return Cost{sq(x)}; };
    auto cmp = [](Cost a, Cost b) { return a.y < b.y; };
    assert(convex_search(-8, 9, obj, left, cmp).first == 1);
    assert(fibonacci_search(-8, 9, obj, left, cmp).second.y == 0);
    assert(ternary_search_int(-8, 9, obj, left, cmp).first == 1);
    assert(argmin_range(-8, 9, obj, cmp) == std::make_pair(1, 2));

    std::mt19937 gen(712563);
    for (int t = 0; t < 10000; ++t) {
        int n = 1 + gen() % 512, l = int(gen() % 1001) - 500, r = l + n;
        int a = gen() % n, b = gen() % n;
        if (a > b) std::swap(a, b);
        std::vector<int> v(n, int(gen() % 1000) - 500);
        for (int i = a; i > 0; --i) v[i - 1] = v[i] + 1 + gen() % 30;
        for (int i = b + 1; i < n; ++i) v[i] = v[i - 1] + 1 + gen() % 30;
        auto f = [&](int x) { assert(l <= x && x < r); return v[x - l]; };
        auto g = [&](int x) { return -f(x); };
        int low = int(std::min_element(v.begin(), v.end()) - v.begin()) + l;
        int high = r - int(std::min_element(v.rbegin(), v.rend()) - v.rbegin());
        assert(argmin_range(l, r, f) == std::make_pair(low, high));
        assert(argmax_range(l, r, g) == std::make_pair(low, high));
        for (SearchTie tie : {left, right}) {
            int x = tie == left ? low : high - 1;
            auto mn = std::make_pair(x, f(x)), mx = std::make_pair(x, g(x));
            assert(ternary_search_int(l, r, f, tie) == mn);
            assert(ternary_search_int<false>(l, r, g, tie) == mx);
            assert(unimodal_search_int(l, r, f, tie) == mn);
            assert(convex_search(l, r, f, tie) == mn);
            assert(minimize_int(l, r, f, tie) == mn && maximize_int(l, r, g, tie) == mx);
            assert(fibonacci_search<false>(l, r, g, tie) == mx);
            std::set<int> seen;
            auto counted = [&](int i) { assert(seen.insert(i).second); return f(i); };
            assert(fibonacci_search(l, r, counted, tie) == mn);
            assert(seen.size() <= 14);
        }
    }
}

void continuous() {
    constexpr double inf = std::numeric_limits<double>::infinity();
    constexpr double big = std::numeric_limits<double>::max();
    auto below = [](double x) { assert(std::isfinite(x)); return x <= 0; };
    auto id = [](double x) { assert(std::isfinite(x)); return x; };
    double ok = -big, ng = big;
    assert(bisect_real(ok, ng, below) == 0 && ok == 0 && ng > 0);
    int calls = 0;
    auto square = [&](double x) { ++calls; return x * x <= 2; };
    ok = 1; ng = std::nextafter(1., 2.);
    assert(bisect_real(ok, ng, square, 1000) == 1 && calls == 0);
    assert(bisect_real_value(0., 2., square, 0) == 0 && calls == 0);
    assert(std::abs(bisect_real_eps(0., 2., square, 1e-9) - std::sqrt(2.)) < 1e-9);
    assert(calls <= 32);
    calls = 0;
    auto large = [&](double x) { ++calls; return x <= 1.25e100; };
    double answer = bisect_real_eps(0., 2e100, large, 0., 1e-6);
    assert(calls <= 22 && std::abs(answer / 1.25e100 - 1) < 1e-6);
    assert(bisect_real_eps(-big, big, below, big, 0.) == 0);
    assert(!exponential_search_real(-big, [](double x) { assert(std::isfinite(x)); return true; }));
    assert(*exponential_search_real(-big, [](double x) { return x == big; }) == big);
    assert(*exponential_search_real(1e100, [](double x) { return x > 1e100; })
           == std::nextafter(1e100, big));
    assert(std::abs(*exponential_search_real(-3., [](double t) { return t >= -std::sqrt(2.); }, 0.25) + std::sqrt(2.)) < 1e-12);
    assert(std::abs(*exponential_search_real(0., square) - std::sqrt(2.)) < 1e-12);
    assert(find_root(-big, big, id) == 0);
    assert(find_root(0., 1., id) == 0 && find_root(-1., 0., id) == 0);
    assert(!find_root(1., 2., id) && !find_root(2., 2., id));
    assert(!inverse_monotone(1., 2., id, 3.));
    assert(inverse_monotone(1., 2., id, 1.) == 1.);
    auto plateau = [](double x) { return std::clamp(x, 1., 2.); };
    assert(inverse_monotone(0., 5., plateau, 2.) == 2.);
    assert(inverse_monotone(0., 5., [&](double x) { return -plateau(x); }, -2.) == 2.);
    assert(ternary_search(-big, big, id).first == -big);
    assert(golden_section_search<false>(-big, big, id).first == big);
    assert(golden_section_search(3., 3., id) == std::make_pair(3., 3.));
    assert(ternary_search<false>(1., 7., id, 0).first == 7);
    assert(argmin_real(1., 7., [](double) { return 0; }) == 1);
    assert(argmax_real(1., 7., [](double) { return 0; }, 100, 0., 0., right) == 7);
    auto quad = [&](double x) { ++calls; return (x - 0.375) * (x - 0.375); };
    calls = 0;
    assert(std::abs(golden_section_search(-1., 1., quad, 100, 1e-12).first - .375) < 1e-12);
    int golden_calls = calls;
    calls = 0;
    assert(std::abs(ternary_search(-1., 1., quad, 100, 1e-12).first - .375) < 1e-12);
    assert(golden_calls <= 64 && 2 * golden_calls < calls);
    calls = 0;
    (void)golden_section_search(1e8, 2e8, quad, 100, 0., 1e-4);
    assert(calls < 30);
    for (int i = -200; i <= 200; ++i) {
        double x = i / 17., target = std::clamp(x, -10., 10.);
        auto f = [&](double t) { return (t - x) * (t - x); };
        auto g = [&](double t) { return -f(t); };
        assert(std::abs(minimize_real(-10., 10., f).first - target) < 1e-12);
        assert(std::abs(maximize_real(-10., 10., g).first - target) < 1e-12);
        assert(std::abs(ternary_search<false>(-10., 10., g).first - target) < 1e-12);
        assert(std::abs(*find_root(-20., 20., [&](double t) { return x - t; }) - x) < 1e-12);
        assert(std::abs(*inverse_monotone(-20., 20., id, x) - x) < 1e-12);
    }
    expect_error([&] { (void)bisect_real_value(0., inf, below); });
    expect_error([&] { (void)bisect_real_value(0., 2., below, -1); });
    expect_error([&] { (void)bisect_real_eps(0., 2., below, -1.); });
    expect_error([&] { (void)exponential_search_real(0., below, 0.); });
    expect_error([&] { (void)golden_section_search(1., 0., id); });
    expect_error([&] { (void)ternary_search(std::nan(""), 1., id); });
    expect_error([&] { (void)inverse_monotone(1., 2., id, inf); });
    auto invalid = [&](double) { return inf; };
    expect_error<std::domain_error>([&] { (void)find_root(-1., 1., invalid); });
    expect_error<std::domain_error>([&] { (void)ternary_search(0., 1., invalid); });
    expect_error<std::domain_error>([&] { (void)golden_section_search(0., 1., invalid); });
}

int main() {
    boundaries();
    discrete();
    continuous();
}
