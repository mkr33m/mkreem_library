#include "../default_includes.hpp"
#include "../default_includes.hpp"
#include <sstream>

int main() {
    std::istringstream in("3 10 20 30");
    auto* saved = std::cin.rdbuf(in.rdbuf());
    INT(n);
    VI(a, int, n);
    std::cin.rdbuf(saved);

    ll sum = 0;
    rep(i, 0, n) sum += a[i];
    debug(sum);
    return sum != 60;
}
