// verification-helper: PROBLEM https://judge.yosupo.jp/problem/consecutive_terms_of_linear_recurrent_sequence
#include "../../../Math/LinearRecurrence.hpp"
#include "../../../Others/FastIO.hpp"
#include "../../../Math/ModInt.hpp"
#include <cstdint>
#include <utility>
#include <vector>

int main() {
    using T = ModInt998244353;
    FastIO io;
    int d, m;
    std::uint64_t k;
    if (!io.read(d, k, m)) return 1;
    std::vector<T> a(d), c(d);
    for (auto* v : {&a, &c}) {
        for (auto& x : *v) {
            int value;
            if (!io.read(value)) return 1;
            x = T::raw(value);
        }
    }
    LinearRecurrence<T> rec(std::move(a), std::move(c));
    const auto values = rec.terms(k, m);
    for (int i = 0; i < m; ++i) {
        io.write(values[i].val(), i + 1 == m ? '\n' : ' ');
    }
}
