// verification-helper: PROBLEM https://judge.yosupo.jp/problem/exp_of_formal_power_series_sparse
#include "../../../Math/SparseFPSExp.hpp"
#include "yosupo_io.hpp"

int main() {
    const int n = io::in.read(), k = io::in.read();
    using Mint = ModInt998244353;
    std::vector<std::pair<int, Mint>> terms(k);
    for (auto& [j, c] : terms) {
        j = io::in.read();
        c = Mint::raw(io::in.read());
    }
    io::out.write_many(sparse_fps_exp(n, terms), ' ');
}
