// verification-helper: PROBLEM https://judge.yosupo.jp/problem/montmort_number_mod
#include "../../../Math/ModInt.hpp"
#include "yosupo_io.hpp"

int main() {
    const int n = io::in.read(), mod = io::in.read();
    using Mint = DynamicModInt<>;
    Mint::set_mod(mod);

    Mint d = 1, i = 0;
    for (int k = 1; k <= n; ++k) {
        // D_k = k D_{k-1} + (-1)^k
        d *= (n < mod ? Mint::raw(k) : ++i);
        if (k & 1) --d;
        else ++d;
        io::out.write(d.val(), k == n ? '\n' : ' ');
    }
}
