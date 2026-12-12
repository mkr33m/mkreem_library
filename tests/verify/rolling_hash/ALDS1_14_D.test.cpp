// verification-helper: PROBLEM https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_14_D
#include <iostream>
#include <string>

#include "../../../String/RollingHash.hpp"
#include "../../../String/suffix_array.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string s;
    int q;
    std::cin >> s >> q;
    const auto sa = suffix_array(s);
    const ForwardRollingHash text(s);
    while (q--) {
        std::string p;
        std::cin >> p;
        const ForwardRollingHash pattern(p);
        const auto it = std::lower_bound(sa.begin(), sa.end(), pattern, [&](int i, const auto& key) {
            return text.less(key, i, text.size(), 0, key.size());
        });
        const bool found = it != sa.end() && text.size() - *it >= pattern.size() &&
                           text.get(*it, *it + pattern.size()) == pattern.all_hash();
        std::cout << found << '\n';
    }
}
