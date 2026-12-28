// verification-helper: PROBLEM https://judge.yosupo.jp/problem/assignment
#include "../../../Graph/Assignment.hpp"
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int n;
    if (!io.read(n)) return 1;
    std::vector<std::vector<int>> a(n, std::vector<int>(n));
    for (auto& row : a) for (int& x : row) io.read(x);
    auto [cost, p] = min_cost_assignment(a);
    io.write(cost);
    io.write_range(p);
}
