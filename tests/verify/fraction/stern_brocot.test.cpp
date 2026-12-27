// verification-helper: PROBLEM https://judge.yosupo.jp/problem/stern_brocot_tree
#include "../../../Math/SternBrocot.hpp"
#include "../../../Others/FastIO.hpp"
#include <string>

int main() {
    FastIO io;
    using S = SternBrocot<int>;
    S::Path path;
    auto print = [&](Fraction<int> x) { io.writeln(x.num(), x.den()); };
    std::string op;
    int t;
    if (!io.read(t)) return 0;
    while (t--) {
        io.read(op);
        int a, b, c, d, k;
        if (op == "ENCODE_PATH") {
            io.read(a, b);
            S::encode(a, b, path);
            io.write(path.size(), path.empty() ? '\n' : ' ');
            for (std::size_t i = 0; i < path.size(); ++i) {
                io.put(path[i].first);
                io.put(' ');
                io.write(path[i].second, i + 1 == path.size() ? '\n' : ' ');
            }
        } else if (op == "DECODE_PATH") {
            io.read(k);
            path.resize(k);
            for (auto& [dir, n] : path) {
                io.read_char(dir);
                io.read(n);
            }
            print(S::decode(path));
        } else if (op == "LCA") {
            io.read(a, b, c, d);
            print(S::lca(a, b, c, d));
        } else if (op == "ANCESTOR") {
            io.read(k, a, b);
            auto x = S::ancestor(a, b, k);
            if (x) print(*x);
            else io.write(-1);
        } else {
            io.read(a, b);
            auto [l, r] = S::range(a, b);
            io.writeln(l.num(), l.den(), r.num(), r.den());
        }
    }
}
