#include "../DataStructure/SWAG.hpp"
#include <chrono>
#include <cstdint>
#include <deque>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace {
struct Affine {
    unsigned a, b;
    Affine(unsigned a, unsigned b) : a(a), b(b) {}
};

bool operator==(Affine x, Affine y) { return x.a == y.a && x.b == y.b; }
Affine id() { return {1, 0}; }
Affine compose(Affine x, Affine y) {
    constexpr unsigned mod = 998244353;
    return {unsigned(std::uint64_t(y.a) * x.a % mod),
            unsigned((std::uint64_t(y.a) * x.b + y.b) % mod)};
}
using Deque = DequeAggregation<Affine, compose, id>;

void check(const Deque& d, const std::deque<Affine>& ref) {
    static_assert(std::is_same_v<decltype(d.front()), const Affine&>);
    static_assert(std::is_same_v<decltype(d.back()), const Affine&>);
    if (d.size() != ref.size() || d.empty() != ref.empty())
        throw std::runtime_error("size mismatch");
    if (!ref.empty() && (!(d.front() == ref.front()) || !(d.back() == ref.back())))
        throw std::runtime_error("endpoint mismatch");
    Affine f = id();
    for (auto x : ref) f = compose(f, x);
    if (!(d.prod() == f && d.all_prod() == f)) throw std::runtime_error("product mismatch");
}

void test_splits() {
    for (int n = 1; n <= 129; ++n) {
        for (bool front : {false, true}) {
            Deque d;
            std::deque<Affine> ref;
            for (int i = 0; i < n; ++i) {
                Affine x(i + 2, i * i + 3);
                if (front) {
                    d.push_back(x);
                    ref.push_back(x);
                } else {
                    d.push_front(x);
                    ref.push_front(x);
                }
            }
            for (int i = 0; i < n; ++i) {
                if (front != bool(i % 2)) {
                    d.pop_front();
                    ref.pop_front();
                } else {
                    d.pop_back();
                    ref.pop_back();
                }
                check(d, ref);
            }
        }
    }
}

void test_random() {
    std::mt19937 rng(51729);
    Deque d;
    std::deque<Affine> ref;
    for (int i = 0; i < 50000; ++i) {
        if (rng() % 512 == 0) {
            d.clear();
            ref.clear();
        } else if (ref.empty() || rng() % 2) {
            Affine x{unsigned(rng() % 1000), unsigned(rng() % 1000)};
            const bool reuse = !ref.empty() && rng() % 4 == 0;
            if (rng() % 2) {
                d.push_back(reuse ? d.back() : x);
                ref.push_back(reuse ? ref.back() : x);
            } else {
                d.push_front(reuse ? d.front() : x);
                ref.push_front(reuse ? ref.front() : x);
            }
        } else if (rng() % 2) {
            d.pop_front();
            ref.pop_front();
        } else {
            d.pop_back();
            ref.pop_back();
        }
        check(d, ref);
    }
}

struct Counted {
    static inline int moves;
    int value;
    explicit Counted(int x) : value(x) {}
    Counted(const Counted&) = default;
    Counted(Counted&&) = default;
    Counted& operator=(const Counted&) = default;
    Counted& operator=(Counted&& x) {
        ++moves;
        value = x.value;
        x.value = -1;
        return *this;
    }
};
Counted add(const Counted& x, const Counted& y) { return Counted(x.value + y.value); }
Counted zero() { return Counted(0); }

void test_move_assignments() {
    for (int n : {1, 2, 3, 4, 5, 4096, 4097}) {
        for (bool front : {false, true}) {
            DequeAggregation<Counted, add, zero> d;
            for (int i = 1; i <= n; ++i) {
                if (front) d.push_back(Counted(i));
                else d.push_front(Counted(i));
            }
            Counted::moves = 0;
            if (front) d.pop_front();
            else d.pop_back();
            // Each retained entry needs at most one value and one product assignment.
            if (Counted::moves > 2 * (n / 2) || d.prod().value != n * (n + 1) / 2 - 1)
                throw std::runtime_error("unexpected rebalance moves or product");
        }
    }
}

// Optional smoke benchmark. Compile with -std=c++17 -O3 -DNDEBUG and pass --bench.
template<bool Reverse, bool Alternate>
void run(const char* name) {
    constexpr int width = 4096, rounds = 512;
    Deque d;
    d.reserve(width + 1);
    auto push = [&](unsigned i) {
        if constexpr (Reverse) d.push_front({i + 2, 3 * i + 1});
        else d.push_back({i + 2, 3 * i + 1});
    };
    std::uint64_t checksum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int r = 0; r < rounds; ++r) {
        if (Alternate || r == 0)
            for (int i = 0; i < width; ++i) push(i);
        for (int i = 0; i < width; ++i) {
            if constexpr (!Alternate) push(r * width + i);
            if (Reverse != (Alternate && i % 2)) d.pop_back();
            else d.pop_front();
            checksum += d.prod().b;
        }
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;
    std::cout << name << ' ' << std::chrono::duration<double, std::milli>(elapsed).count()
              << " ms " << checksum << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--bench") {
        run<false, false>("sliding");
        run<true, false>("reverse");
        run<false, true>("alternating");
        run<true, true>("reverse-alternating");
    } else {
        test_splits();
        test_random();
        test_move_assignments();
    }
}
