// verification-helper: PROBLEM https://atcoder.jp/contests/abc014/tasks/abc014_3
#include "../../../DataStructure/Imos.hpp"
#include <algorithm>
#include <iostream>

int main() {
    int n;
    std::cin >> n;
    Imos<int> imos(1000001);
    while (n--) {
        int a, b;
        std::cin >> a >> b;
        imos.add(a, b + 1, 1);
    }
    auto result = imos.build();
    std::cout << *std::max_element(result.begin(), result.end()) << '\n';
}
