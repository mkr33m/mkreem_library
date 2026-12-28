// verification-helper: PROBLEM https://judge.yosupo.jp/problem/kth_term_of_linearly_recurrent_sequence
#include "../../../Math/LinearRecurrence.hpp"
#include "../../../Others/FastIO.hpp"
#include "../../../Math/ModInt.hpp"
#include <cstdint>
#include <vector>

int main() {
    using T = ModInt998244353;
    FastIO io;
    int d;
    std::uint64_t k;
    if (!io.read(d, k)) return 1;
    std::vector<T> a(d), c(d);
    for (auto* v : {&a, &c}) {
        for (auto& x : *v) {
            int value;
            if (!io.read(value)) return 1;
            x = T::raw(value);
        }
    }
    io.write(linear_recurrence(a, c, k).val());
}
