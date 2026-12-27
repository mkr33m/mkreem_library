// verification-helper: PROBLEM https://atcoder.jp/contests/abc293/tasks/abc293_e
#include "../../../Math/LinearRecurrence.hpp"
#include "../../../Others/FastIO.hpp"
#include <atcoder/modint>
#include <cstdint>

int main() {
    FastIO io;
    int a, m;
    std::uint64_t x;
    if (!io.read(a, x, m)) return 1;
    atcoder::modint::set_mod(m);
    LinearRecurrence<atcoder::modint> powers({1}, {a});
    io.write(powers.prefix_sum(x).val());
}
