// verification-helper: PROBLEM https://judge.yosupo.jp/problem/many_aplusb_128bit
#define LOCAL
#include "../../../Others/Debug.hpp"
#include "../../../Others/INT128.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    debug::set_output(std::cout);
    debug::set_symbolic(false);
    int t;
    std::cin >> t;
    while (t--) {
        __int128_t a = 0, b = 0;
        std::cin >> a >> b;
        debug::debug_print(a + b);
        std::cout << '\n';
    }
}
