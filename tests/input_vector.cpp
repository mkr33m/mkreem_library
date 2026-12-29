#include "../Others/Input.hpp"
#include <cassert>
#include <sstream>

using V = std::vector<int>;
using Rows = std::vector<V>;
using Wide = std::vector<long long>;

template <class F>
void sample(F test) {
    std::istringstream in("1 2 3 4 5 6 7 8 9 10 11");
    auto* old = std::cin.rdbuf(in.rdbuf());
    test();
    assert(std::cin);
    std::cin.rdbuf(old);
}

struct Value { int n; };
std::istream& operator>>(std::istream& in, Value& x) { return in >> x.n; }

template <int x, int in>
void check_template() {
    VI(a, x);
    VI2_(b, c, in);
    assert(a == V({1, 2}) && b == V({3}) && c == V({4}));
}

int main() {
    sample(check_template<2, 1>);
    sample([] {
        VI(a, Value, 2);
        assert(a[0].n == 1 && a[1].n == 2);
    });
    {
        std::istringstream in("-2147483648");
        auto* old = std::cin.rdbuf(in.rdbuf());
        INTD(x);
        assert(x == INT_MIN && std::cin.fail());
        std::cin.rdbuf(old);
    }
    sample([] {
        int i = 2, j = 1, k = 3;
        VI(a, i);
        VVI(b, i, j);
        VVVI(c, i, j, k);
        assert(a == V({1, 2}) && b == Rows({{3}, {4}}));
        assert(c.size() == 2 && c[0] == Rows({{5, 6, 7}}) && c[1] == Rows({{8, 9, 10}}));
    });
    sample([] {
        VI2(a, b, 2);
        assert((Rows{a, b} == Rows{{1, 2}, {3, 4}}));
    });
    sample([] {
        int calls = 0;
        auto size = [&] { ++calls; return 2; };
        VI3(i, j, k, size());
        assert(calls == 1 && (Rows{i, j, k} == Rows{{1, 2}, {3, 4}, {5, 6}}));
    });
    sample([] {
        VI4(a, b, c, d, 2);
        assert((Rows{a, b, c, d} == Rows{{1, 2}, {3, 4}, {5, 6}, {7, 8}}));
    });
    sample([] {
        VI5(a, b, c, d, e, 2);
        assert((Rows{a, b, c, d, e} == Rows{{1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 10}}));
    });
    sample([] {
        VI2(a, b, 1, 2);
        VI3(c, d, e, 2, 0, 1);
        assert((Rows{a, b, c, d, e} == Rows{{1}, {2, 3}, {4, 5}, {}, {6}}));
    });
    sample([] {
        VI4(a, b, c, d, 1, 3, 2, 0);
        assert((Rows{a, b, c, d} == Rows{{1}, {2, 3, 4}, {5, 6}, {}}));
    });
    sample([] {
        VI5(a, b, c, d, e, 1, 2, 0, 3, 1);
        assert((Rows{a, b, c, d, e} == Rows{{1}, {2, 3}, {}, {4, 5, 6}, {7}}));
    });
    sample([] {
        VI2_(a, b, 2);
        VI3_(c, d, e, 2);
        assert((Rows{a, b, c, d, e} == Rows{{1, 3}, {2, 4}, {5, 8}, {6, 9}, {7, 10}}));
    });
    sample([] {
        int n = 2;
        VI4_(a, b, c, d, n++);
        assert(n == 3 && (Rows{a, b, c, d} == Rows{{1, 5}, {2, 6}, {3, 7}, {4, 8}}));
    });
    sample([] {
        VI5_(a, b, c, d, e, 2);
        assert((Rows{a, b, c, d, e} == Rows{{1, 6}, {2, 7}, {3, 8}, {4, 9}, {5, 10}}));
    });
    sample([] {
        VI3(a, b, c, long long, 1, 0, 2);
        VI4_(d, e, f, g, long long, 1);
        assert(a == Wide({1}) && b.empty() && c == Wide({2, 3}));
        assert(d == Wide({4}) && e[0] == 5 && f[0] == 6 && g[0] == 7);
    });
    sample([] {
        VI4(i, j, k, l, long long, 0, 1, 2, 1);
        VI3_(a, b, c, long long, 2);
        assert(i.empty() && j == Wide({1}) && k == Wide({2, 3}) && l[0] == 4);
        assert(a == Wide({5, 8}) && b == Wide({6, 9}) && c == Wide({7, 10}));
    });
    sample([] {
        VI2(a, b, int, 1, 2);
        VI2_(c, d, int, 2);
        VI5(e, f, g, h, i, int, 1, 1, 0, 1, 1);
        VI5_(j, k, l, m, n, int, 0);
        assert((Rows{a, b, c, d} == Rows{{1}, {2, 3}, {4, 6}, {5, 7}}));
        assert((Rows{e, f, g, h, i} == Rows{{8}, {9}, {}, {10}, {11}}));
        assert(j.empty() && k.empty() && l.empty() && m.empty() && n.empty());
    });
    sample([] {
        int n = 1;
        VI(a, int, n ? 2 : 0);
        VVI(b, int, n++, 2);
        VVVI(c, int, 1, 1, n++);
        assert(n == 3 && a == V({1, 2}) && b == Rows({{3, 4}}) && c[0] == Rows({{5, 6}}));
    });
}
