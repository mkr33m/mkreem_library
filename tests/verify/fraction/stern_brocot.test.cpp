// verification-helper: PROBLEM https://judge.yosupo.jp/problem/stern_brocot_tree
#include "../../../Math/SternBrocot.hpp"
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    using S = SternBrocot<int>;
    S::Path path;
    auto print = [](Fraction<int> x) { std::cout << x.num() << ' ' << x.den(); };
    int t;
    std::cin >> t;
    while (t--) {
        std::string op;
        std::cin >> op;
        int a, b, c, d, k;
        if (op == "ENCODE_PATH") {
            std::cin >> a >> b;
            S::encode(a, b, path);
            std::cout << path.size();
            for (auto [dir, n] : path) std::cout << ' ' << dir << ' ' << n;
        } else if (op == "DECODE_PATH") {
            std::cin >> k;
            path.resize(k);
            for (auto& [dir, n] : path) std::cin >> dir >> n;
            print(S::decode(path));
        } else if (op == "LCA") {
            std::cin >> a >> b >> c >> d;
            print(S::lca(a, b, c, d));
        } else if (op == "ANCESTOR") {
            std::cin >> k >> a >> b;
            auto x = S::ancestor(a, b, k);
            if (x) print(*x);
            else std::cout << -1;
        } else {
            std::cin >> a >> b;
            auto [l, r] = S::range(a, b);
            print(l);
            std::cout << ' ';
            print(r);
        }
        std::cout << '\n';
    }
}
