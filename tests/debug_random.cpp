#define LOCAL
#include "../Others/Debug.hpp"
#include <algorithm>
#include <bitset>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {
std::ostringstream out;
std::mt19937_64 rng(20261222);

void expect(const std::string& expected) {
    if (out.str() != expected) {
        std::cerr << "Expected: " << expected << "\nActual: " << out.str() << '\n';
        std::abort();
    }
    out.str("");
}

template<class Compare>
void check_heap(const std::vector<int>& a, std::size_t k, Compare cmp) {
    std::priority_queue<int, std::vector<int>, Compare> heap(cmp, a);
    auto copy = heap;
    debug::set_max_elements(k);
    debug::debug_print(heap);
    std::string s = "priority_queue[";
    for (std::size_t i = 0; !copy.empty(); ++i) {
        if (heap.empty() || heap.top() != copy.top()) std::abort();
        if (i < k) s += (i ? ", " : "") + std::to_string(copy.top());
        heap.pop();
        copy.pop();
    }
    if (!heap.empty()) std::abort();
    if (a.size() > k) s += k ? ", ..." : "...";
    s += ']';
    if (a.size() > k) s += " (size=" + std::to_string(a.size()) + ")";
    expect(s);
}

void check_slice(const std::vector<int>& a) {
    int l = int(rng() % 80) - 8, r = int(rng() % 80) - 8;
    debug_slice(a, l, r);
    std::string s = "[";
    for (int i = 0; i < int(a.size()); ++i) {
        if (i < l || i >= r) continue;
        if (s.size() > 1) s += ", ";
        s += std::to_string(i) + ": " + std::to_string(a[i]);
    }
    expect("a, l, r = " + s + "]\n");
}

void check_bits() {
    std::uint64_t x = rng();
    int n = int(rng() % 73) - 4;
    debug_bits(x, n);
    std::string bits = std::bitset<64>(x).to_string().substr(64 - std::clamp(n, 0, 64));
    std::string indices;
    for (std::size_t i = 0; i < bits.size(); ++i) {
        if (bits[bits.size() - 1 - i] == '0') continue;
        if (!indices.empty()) indices += ", ";
        indices += std::to_string(i);
    }
    auto count = std::count(bits.begin(), bits.end(), '1');
    expect("x, n = 0b" + bits + " (popcount=" + std::to_string(count) + ", set=[" + indices + "])\n");
}

void check_diff() {
    std::vector<std::vector<int>> a(rng() % 8);
    for (auto& row : a) row.assign(rng() % 8, 17);
    auto b = a;
    std::string first;
    for (std::size_t i = 0; i < b.size(); ++i) {
        if (rng() % 3) continue;
        auto j = rng() % (b[i].size() + 1);
        bool append = j == b[i].size();
        if (append) b[i].push_back(29);
        else b[i][j] = 29;
        if (!first.empty()) continue;
        first = "a vs b\n  [" + std::to_string(i) + "][" + std::to_string(j) + "] ";
        if (append) first += "length mismatch: " + std::to_string(j) + " != " + std::to_string(j + 1) + "\n";
        else first += "17 != 29\n";
    }
    debug_diff_first(a, b);
    expect(first);
}
} // namespace

int main() {
    debug::set_output(out);
    debug::set_show_line(false);
    debug::set_expand_adapters(true);
    for (int t = 0; t < 1000; ++t) {
        std::vector<int> a(rng() % 65);
        for (int& x : a) x = int(rng() % 31) - 15;
        check_heap(a, rng() % 24, std::less<int>{});
        check_heap(a, rng() % 24, std::greater<int>{});
        debug::set_max_elements(64);
        check_slice(a);
        check_bits();
        check_diff();
    }
}
