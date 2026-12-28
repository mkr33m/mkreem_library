// verification-helper: PROBLEM https://judge.yosupo.jp/problem/find_linear_recurrence
#include "../../../Math/LinearRecurrence.hpp"
#include "../../../Others/FastIO.hpp"
#include "../../../Math/ModInt.hpp"
#include <vector>

int main() {
    using T = ModInt998244353;
    FastIO io;
    int n;
    if (!io.read(n)) return 1;
    std::vector<T> a(n);
    for (auto& x : a) {
        int value;
        if (!io.read(value)) return 1;
        x = T::raw(value);
    }
    const auto c = berlekamp_massey(a);
    io.write(c.size());
    if (c.empty()) io.put('\n');
    for (std::size_t i = 0; i < c.size(); ++i) {
        io.write(c[i].val(), i + 1 == c.size() ? '\n' : ' ');
    }
}
