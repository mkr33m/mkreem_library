#include "../default_includes.hpp"
#include <cassert>
#include <climits>
#include <tuple>
#include <utility>

using V = std::vector<int>;
using Rows = std::vector<V>;

int main() {
    INT(n);
    LL(w);
    CHAR(ch);
    INTD(u, v);
    VID(p, n);
    VS(s, n);
    assert(n == 2 && w == -5000000000LL && ch == '#');
    assert(u == 0 && v == 6 && p == V({1, 0}));
    assert(s == std::vector<std::string>({".#", "#."}));

    {
        VI2_D(a, b, n);
        assert((Rows{a, b} == Rows{{0, 2}, {1, 3}}));
    }
    {
        VI3_D(a, b, c, n);
        assert((Rows{a, b, c} == Rows{{0, 3}, {1, 4}, {2, 5}}));
    }
    {
        VI4_D(a, b, c, d, n);
        assert((Rows{a, b, c, d} == Rows{{0, 4}, {1, 5}, {2, 6}, {3, 7}}));
    }
    {
        VI5_D(a, b, c, d, e, n);
        assert((Rows{a, b, c, d, e} == Rows{{0, 5}, {1, 6}, {2, 7}, {3, 8}, {4, 9}}));
    }
    {
        VI3(a, b, c, n);
        assert((Rows{a, b, c} == Rows{{1, 2}, {3, 4}, {5, 6}}));
    }
    {
        VI4(a, b, c, d, n);
        assert((Rows{a, b, c, d} == Rows{{1, 2}, {3, 4}, {5, 6}, {7, 8}}));
    }

    using Item = std::pair<int, std::tuple<char, std::string, long long>>;
    std::vector<Item> items(n);
    int last = 0;
    input::read(items, last);
    assert((items[0] == Item{3, {'x', "ab", 6000000000LL}}));
    assert((items[1] == Item{-7, {'?', "cd", -9LL}}));
    assert(last == 42);
    VI(chars, char, 3);
    assert(std::string(chars.begin(), chars.end()) == "abc");
    DOUBLE(x);
    LD(y);
    READ(__int128_t, big);
    assert(x == 1.25 && y == -0.5L && big == (__int128_t(1) << 100));
    VI2_(a_bits, b_bits, bool, 2);
    assert(!a_bits[0] && !a_bits[1] && b_bits[0] && b_bits[1]);
    VVI(table, n, n);
    assert((table == Rows{{1, 2}, {3, 4}}));

    // FastIO のバッファを越える長さで、配列一括読みと直後の入力を確認する。
    VI(values, 20000);
    for (int i = 0; i < 20000; ++i) assert(values[i] == i - 10000);
#ifdef INPUT_FASTIO
    int tail = 0;
    assert(input::io.read(tail) && tail == 91);
#else
    INT(tail);
    assert(tail == 91);
#endif
    VID(empty, 0);
    assert(empty.empty() && std::cin);
    int missing = 13;
    input::read(missing);
    assert(std::cin.fail() && missing == 13);
    CHAR(no_char);
    INTD(no_index);
    assert(no_char == 0 && no_index == 0);
}
