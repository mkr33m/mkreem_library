#include "../Algorithm/MonotonicStack.hpp"
#include <array>
#include <chrono>
#include <climits>
#include <deque>
#include <iostream>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>

namespace {
using Indices = std::vector<int>;

// 比較用。答えをリンクとしてたどる従来の実装。
template<bool Left, class A, class Compare>
Indices linked(const A& a, Compare better, bool strict) {
    const int n = monotonic_detail::length(a);
    Indices result(n);
    int p = Left ? -1 : n;
    for (int j = 0; j < n; ++j) {
        int i = Left ? j : n - 1 - j;
        while (p != (Left ? -1 : n)
            && (strict ? !better(a[p], a[i]) : better(a[i], a[p]))) p = result[p];
        result[i] = p;
        p = i;
    }
    return result;
}

// 比較用。スタックの領域は初期化せず、使う位置だけ書き込む。
template<bool Left, class A, class Compare>
Indices contiguous(const A& a, Compare better, bool strict) {
    const int n = monotonic_detail::length(a);
    Indices result(n);
    std::unique_ptr<int[]> stack(new int[n]);
    int size = 0;
    for (int j = 0; j < n; ++j) {
        const int i = Left ? j : n - 1 - j;
        while (size) {
            const int p = stack[size - 1];
            if (strict ? better(a[p], a[i]) : !better(a[i], a[p])) break;
            --size;
        }
        result[i] = size ? stack[size - 1] : (Left ? -1 : n);
        stack[size++] = i;
    }
    return result;
}

template<bool Left, class A, class Compare>
void check(const A& a, Compare better, bool strict) {
    const int n = int(a.size());
    Indices expected(n);
    for (int i = 0; i < n; ++i) {
        const int step = Left ? -1 : 1;
        int j = i + step;
        for (; 0 <= j && j < n; j += step) {
            if (better(a[j], a[i]) || (!strict && !better(a[i], a[j]))) break;
        }
        expected[i] = j;
    }
    if (monotonic_detail::nearest<Left>(a, better, strict) != expected
        || linked<Left>(a, better, strict) != expected
        || contiguous<Left>(a, better, strict) != expected)
        throw std::runtime_error("nearest mismatch");
}

template<class A>
void check_all(const A& a) {
    // 異なる値が同順位になる比較。INT_MIN も扱えるようにする。
    auto magnitude = [](long long x) { return x < 0 ? -x : x; };
    auto by_magnitude = [&](int x, int y) { return magnitude(x) < magnitude(y); };
    for (bool strict : {false, true}) {
        auto both = [&](auto better) {
            check<true>(a, better, strict);
            check<false>(a, better, strict);
        };
        both(std::less<>{});
        both(std::greater<>{});
        both(by_magnitude);
    }
}

void test() {
    for (int n = 0, limit = 1; n <= 9; ++n, limit *= 3) {
        for (int mask = 0; mask < limit; ++mask) {
            std::vector<int> a(n);
            int x = mask;
            for (int& v : a) {
                v = x % 3 - 1;
                x /= 3;
            }
            check_all(a);
        }
    }
    check_all(std::deque<int>{INT_MIN, INT_MAX, -1, 1, 0, INT_MIN});
    check_all(std::vector<bool>{true, true, false, true, false, false});
    std::mt19937 rng(359);
    for (int t = 0; t < 1000; ++t) {
        std::vector<int> a(rng() % 257);
        const int range = t % 2 ? 7 : 1000001;
        for (int& x : a) x = int(rng() % range) - range / 2;
        check_all(a);
    }
}

// --bench で同じ入力の左右・大小・strict の全 8 通りを 1 回ずつ合計する。
void compare(const char* name, const std::vector<int>& a) {
    using Clock = std::chrono::steady_clock;
    std::array<Clock::duration, 3> elapsed{};
    int first = 0;
    auto run = [&](auto left, auto better, bool strict) {
        constexpr bool L = decltype(left)::value;
        using Scan = Indices (*)(const std::vector<int>&, decltype(better), bool);
        const Scan scans[] = {linked<L>, contiguous<L>, monotonic_detail::nearest<L>};
        const auto expected = linked<L>(a, better, strict);
        for (int k = 0; k < 3; ++k) {
            const int id = (first + k) % 3;
            auto start = Clock::now();
            auto result = scans[id](a, better, strict);
            elapsed[id] += Clock::now() - start;
            if (result != expected) throw std::runtime_error(name);
        }
        ++first;
    };
    for (bool strict : {false, true}) {
        run(std::true_type{}, std::less<>{}, strict);
        run(std::false_type{}, std::less<>{}, strict);
        run(std::true_type{}, std::greater<>{}, strict);
        run(std::false_type{}, std::greater<>{}, strict);
    }
    std::cout << name;
    for (auto d : elapsed) std::cout << ' ' << std::chrono::duration<double, std::milli>(d).count();
    std::cout << '\n';
}
} // namespace

int main(int argc, char** argv) {
    test();
    if (argc != 2 || std::string(argv[1]) != "--bench") return 0;
    constexpr int n = 300000;
    std::vector<int> a(n);
    std::mt19937 rng(817);
    std::cout << "ms: input linked contiguous nearest\n";
    for (int i = 0; i < n; ++i) a[i] = i;
    compare("ascending", a);
    for (int i = 0; i < n; ++i) a[i] = -i;
    compare("descending", a);
    for (int i = 0; i < n; ++i) a[i] = i % 64;
    compare("sawtooth", a);
    for (int& x : a) x = 0;
    compare("equal", a);
    for (int& x : a) x = rng() % 8;
    compare("few", a);
    for (int& x : a) x = int(rng() & 0x7fffffff);
    compare("random", a);
}
