#include <cassert>
#include <climits>
#include <iomanip>
#include <sstream>

#ifdef INPUT_FIRST
#include "../default_includes.hpp"
#endif
#include "../Graph/Tree.hpp"
#include "../String/AhoCorasick.hpp"
#include "../default_includes.hpp"
#include "../String/Grid.hpp"
#include "../DataStructure/PrefixSum2D.hpp"
#include "../DataStructure/Segtree2D.hpp"
#include "../DataStructure/RangeSet.hpp"

int add_int(int a, int b) { return a + b; }
int zero() { return 0; }

struct Value { int n; };
std::ostream& operator<<(std::ostream& os, const Value& v) { return os << 'v' << v.n; }

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    INT(n, m);
    Graph<> g(n);
    g.read_undirected(m);
    assert(g.edge_count() == 2 && g[1][1].to == 2);
    out(g.edge_count());
    out(n, m, g[2][0].to);
    Graph<double> h(n);
    h.read_weighted_directed(1, 0);
    assert(h[0][0].to == 2 && h[0][0].cost == -0.5);
    Tree<long long> tree(n);
    tree.read_weighted_undirected();
    assert(tree.get_weighted_depth(2) == 5000000003LL);
    INTD(i);
    out(tree.get_parent(i), tree.get_weighted_depth(i));
    yesno(i == 2);
    yesno(false);
    Tree<> parents(n);
    parents.read_parents();
    assert(parents.get_parent(2) == 1 && parents.get_depth(2) == 2);

    std::istringstream other("xy 11 12");
    Grid<char> grid(1, 2);
    grid.read(other);
    std::ostringstream os;
    grid.write(os, true);
    assert(os.str() == "x y\n");
    assert(grid.read());
    grid.print();
    Grid<__int128_t> wide(1, 1);
    assert(wide.read());
    wide.print();
    std::istringstream wide_in("-123");
    assert(wide.read(wide_in));
    std::ostringstream wide_out;
    wide.write(wide_out);
    assert(wide_out.str() == "-123\n");
    using Table = Segtree2D<int, add_int, zero>;
    assert(Table::read(1, 1, other).all_prod() == 11);
    assert(PrefixSum2D<>::read(1, 1, other).total() == 12);
    auto sums = PrefixSum2D<>::read(2, 2);
    auto table = Table::read(1, 2);
    out(sums.total(), table.all_prod());
    AhoCorasick<26, 'a'> ac(2);
    ac.read();
    out(ac.count(std::string("aba")));
    RangeSet<int> ranges;
    ranges.insert(2, 4);
    ranges.output();

    out();
    out(std::vector<int>{});
    out(std::vector<bool>{true, false});
    out(std::make_pair('A', "bc"), std::tuple<>{}, std::array<int, 2>{3, 4});
    out(std::vector<std::vector<int>>{{1}, {}, {2, 3}}, std::make_tuple(4, 5));
    out(LLONG_MIN, ULLONG_MAX, __int128_t(1) << 100);
    std::cout << std::fixed << std::setprecision(3);
    out(1.25, Value{7}, false);
    out(std::string(65537, 'a'));
#ifdef INPUT_FASTIO
    input::io.write_int(-8);
    input::io.put(' ');
#else
    std::cout << "-8 ";
#endif
    VI(v, 30000);
    out(v);
    INT(last);
    assert(last == 91);
    out(last);
    Graph<> partial(n);
    partial.read_directed(2);
    assert(!std::cin && partial.edge_count() == 1);
}
