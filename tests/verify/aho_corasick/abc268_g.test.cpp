// verification-helper: PROBLEM https://atcoder.jp/contests/abc268/tasks/abc268_g
#include "../../../String/WeightedAhoCorasick.hpp"
#include <algorithm>
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    WeightedAhoCorasick<26, 'a'> dict;
    // 逆順で登録すると元の接頭辞関係が失敗木の祖先関係になる。
    for (int i = 0; i < n; ++i) {
        std::string s;
        std::cin >> s;
        std::reverse(s.begin(), s.end());
        dict.add(s);
    }
    dict.build();
    const auto& ac = dict.automaton();
    std::vector<int> sub(ac.size());
    for (int v : ac.reverse_bfs_order()) if (v)
        sub[ac.failure_link(v)] += sub[v] + ac.terminal_count(v);
    for (int i = 0; i < n; ++i) {
        int v = ac.getID(i);
        dict.disable(i);
        long long prefix = dict.score(v);
        dict.enable(i);
        // 真の接頭辞は必ず前、真の延長は必ず後、その他は確率 1/2 で前。
        std::cout << (n + 1 + prefix - sub[v]) * 499122177 % 998244353 << '\n';
    }
}
