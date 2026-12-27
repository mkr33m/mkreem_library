// verification-helper: PROBLEM https://atcoder.jp/contests/abc308/tasks/abc308_c
#include "../../../Math/FractionCompare.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int n;
    if (!io.read(n)) return 0;
    std::vector<std::pair<int, int>> rates(n);
    for (auto& [a, b] : rates) {
        io.read(a, b);
        b += a;
    }
    auto order = fraction_argsort(rates, true);
    for (int i = 0; i < n; ++i) io.write(order[i] + 1, i + 1 == n ? '\n' : ' ');
}
