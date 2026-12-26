// verification-helper: PROBLEM https://judge.yosupo.jp/problem/many_aplusb
#include "../../../Others/FastIO.hpp"

int main() {
    FastIO io;
    int t;
    if (!io.read(t)) return 1;
    while (t--) {
        unsigned long long a, b;
        if (!io.read(a, b)) return 1;
        io.write(a + b);
    }
}
