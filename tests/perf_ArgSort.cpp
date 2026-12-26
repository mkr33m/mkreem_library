// g++ -std=c++17 -O2 tests/perf_ArgSort.cpp -o perf_ArgSort
// 引数なしで検証、--bench で各入力の arg_sort だけを 1 回ずつ計測する。
#include "../Geometry/ArgSort.hpp"

#include <chrono>
#include <climits>
#include <iostream>
#include <random>
#include <string>

namespace {

template <class T>
using Point = std::pair<T, T>;
template <class T>
using Points = std::vector<Point<T>>;

// 同偏角のない既知の順序を逆順から復元する。
template <class T>
void check_reverse(Points<T> expected, ArgOrder order) {
    Points<T> v(expected.rbegin(), expected.rend());
    arg_sort(v, order);
    if (v != expected) throw std::logic_error("wrong boundary order");
}

template <class T>
void check(Points<T> input, ArgOrder order) {
    auto v = arg_sorted(input, order);
    // 非原点の比較オブジェクトは常に拡張した中心差を使う。全組の逆転を調べる。
    for (std::size_t i = 0; i < v.size(); ++i)
        for (std::size_t j = 0; j < i; ++j)
            if (order(v[i], v[j])) throw std::logic_error("inverted pair");
    std::sort(input.begin(), input.end());
    std::sort(v.begin(), v.end());
    if (input != v) throw std::logic_error("not a permutation");
}

void check_offsets() {
    // x 差が 2^32-1。y=0,1 との積は signed 64 bit の上限を挟む。
    check_reverse<int>({{INT_MAX, INT_MIN}, {INT_MAX, 0}, {INT_MAX, 1}, {INT_MIN, INT_MAX}},
                       ArgOrder({INT_MIN, INT_MIN}, {1, 0}));
    // 差は -2^63 と 2^63-1 まで。第 2 象限の隣接 2 点の外積は 1。
    using P = Point<long long>;
    P c{1, -1};
    Points<long long> edge = {c, {2, -1}, {1, 0}, {LLONG_MIN + 1, LLONG_MAX - 1},
                              {LLONG_MIN + 2, LLONG_MAX - 2}, {LLONG_MIN + 1, -1}};
    check_reverse(edge, ArgOrder(c));
    std::reverse(edge.begin(), edge.end());
    for (P outside : {P{LLONG_MIN, 0}, P{0, LLONG_MAX}}) {
        edge.push_back(outside); // 一方の成分だけが 1 はみ出す
        check(edge, ArgOrder(c, {LLONG_MIN, LLONG_MAX}, true));
        check(edge, ArgOrder::atan2(c));
        edge.pop_back();
    }

    using U = unsigned long long;
    Points<U> u = {{0, 2}, {2, 1}, {1, 1}, {ULLONG_MAX - 1, 2}};
    check(u, ArgOrder(P{LLONG_MAX, 1}));
    check(u, ArgOrder(P{-1, 1})); // x 差の最大値は 2^64-1
    u.emplace_back(ULLONG_MAX, 3);
    try {
        arg_sort(u, ArgOrder(P{-1, 1}));
        throw std::logic_error("accepted a difference of 2^64");
    } catch (const std::out_of_range&) {}
}

void check_random() {
    std::mt19937_64 rng(701);
    std::uniform_int_distribution<long long> coord(LLONG_MIN / 2, LLONG_MAX / 2);
    for (int i = 0; i < 300; ++i) {
        Point<long long> c{coord(rng), coord(rng)};
        Points<long long> v = {c, c, {c.first + 1, c.second}, {c.first + 2, c.second}};
        for (int j = 0; j < 50; ++j) v.emplace_back(coord(rng), coord(rng));
        check(v, ArgOrder(c, {2, -3}, i % 2));
        check(v, ArgOrder::atan2(c));
    }
}

template <class T>
void run(const char* name, Points<T> v, ArgOrder order) {
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    arg_sort(v, order);
    auto elapsed = Clock::now() - start;
    if (!is_arg_sorted(v, order)) throw std::logic_error("not sorted");
    std::cout << sizeof(T) * 8 << ',' << name << ','
              << std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count() << '\n';
}

template <class T>
void bench() {
    constexpr int n = 100000;
    Point<T> c{102030405, -506070809};
    std::mt19937 rng(23456);
    std::uniform_int_distribution<int> coord(-1000000000, 1000000000);
    Points<T> v(n);
    for (auto& [x, y] : v) {
        x = coord(rng);
        y = coord(rng);
    }
    run("origin", v, ArgOrder());
    run("shifted", v, ArgOrder(c));
    run("atan2", v, ArgOrder::atan2(c));
    run("clockwise", v, ArgOrder(c, {2, -3}, true));
    run("wide", v, ArgOrder({LLONG_MIN, LLONG_MAX}, {1, 0}));
    for (int i = 0; i < n; ++i) {
        if (i % 2) v[i].first = c.first;
        else v[i].second = c.second;
        if (i % 32 == 0) v[i] = c;
    }
    run("axes", v, ArgOrder(c));
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--bench") {
        std::cout << "bits,case,us\n";
        bench<int>();
        bench<long long>();
    } else {
        check_offsets();
        check_random();
        std::cout << "ArgSort offset checks passed.\n";
    }
}
