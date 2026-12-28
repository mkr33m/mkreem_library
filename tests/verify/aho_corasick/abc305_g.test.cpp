// verification-helper: PROBLEM https://atcoder.jp/contests/abc305/tasks/abc305_g
#include "../../../String/AhoCorasick.hpp"
#include "../../../Math/Matrix.hpp"
#include "../../../Math/ModInt.hpp"

int main() {
    using Mint = ModInt998244353;
    long long n;
    int m;
    std::cin >> n >> m;
    AhoCorasick<2, 'a'> ac(m);
    ac.read();
    Mat<Mint> a(ac.transition_matrix<Mint>());
    Mint ans = 0;
    for (Mint x : a.pow(n).row(0)) ans += x;
    std::cout << ans.val() << '\n';
}
