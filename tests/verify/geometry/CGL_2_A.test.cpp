// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=CGL_2_A
#include "aoj_io.hpp"

using namespace geom;
using namespace aoj_geometry;

int main() {
    setup_io();
    int q;
    std::cin >> q;
    while (q--) {
        Line a = read_line(), b = read_line();
        std::cout << (is_parallel(a, b) ? 2 : is_orthogonal(a, b) ? 1 : 0) << '\n';
    }
}
