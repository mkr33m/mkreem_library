// verification-helper: PROBLEM https://atcoder.jp/contests/abc293/tasks/abc293_e
#include "../../../Math/LinearRecurrence.hpp"
#include "../../../Others/FastIO.hpp"
#include "../../../Math/ModInt.hpp"
#include <cstdint>

int main() {
    FastIO io;
    int a, m;
    std::uint64_t x;
    if (!io.read(a, x, m)) return 1;
    ModInt::set_mod(m);
    LinearRecurrence<ModInt> powers({1}, {a});
    io.write(powers.prefix_sum(x).val());
}
