// verification-helper: PROBLEM https://judge.yosupo.jp/problem/static_range_inversions_query
#include "../../../Algorithm/Mo.hpp"
#include "library_checker_io.hpp"

int main() {
    using mo_verify::read_int;
    const int n = read_int(), q = read_int();
    std::vector<int> a(n);
    for (int& x : a) x = read_int();
    std::vector<std::pair<int, int>> queries(q);
    for (auto& [l, r] : queries) {
        l = read_int();
        r = read_int();
    }
    mo_verify::write_answers(mo_range_inversions(a, queries));
}
