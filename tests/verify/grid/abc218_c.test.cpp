// verification-helper: PROBLEM https://atcoder.jp/contests/abc218/tasks/abc218_c
#include "../../../String/Grid.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    Grid<char> a(n, n), b(n, n);
    a.read();
    b.read();
    a.trim('.');
    b.trim('.');
    std::cout << (a.is_rotation_equal(b) ? "Yes" : "No") << '\n';
}
