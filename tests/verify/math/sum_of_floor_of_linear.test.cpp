// verification-helper: PROBLEM https://judge.yosupo.jp/problem/sum_of_floor_of_linear
#include "../../../Math/floor_sum.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int t;
    if (!io.read(t)) return 1;
    while (t--) {
        unsigned n, m, a, b;
        if (!io.read(n, m, a, b)) return 1;
        io.write(math::floor_sum(n, m, a, b));
    }
}
