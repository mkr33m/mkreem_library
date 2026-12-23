#define LOCAL
#include "../Others/Debug.hpp"
#include "../default_includes.hpp"
#include "../DataStructure/Segtree.hpp"
#include "../DataStructure/UnionFind.hpp"
#include "../Graph/Graph.hpp"
#include "../Graph/Tree.hpp"
#include "../Others/INT128.hpp"
#include "../Others/Ops.hpp"
#include "../String/Grid.hpp"
#include "../Math/Matrix.hpp"
#include "../String/AhoCorasick.hpp"
#include "../String/RollingHash.hpp"
#include "../ac-library/atcoder/modint.hpp"

#include <array>
#include <bitset>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <forward_list>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <list>
#include <map>
#include <optional>
#include <queue>
#include <set>
#include <sstream>
#include <stack>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace {
std::ostringstream log_stream;

void check(bool ok, int line) {
    if (!ok) {
        std::cerr << "debug.cpp:" << line << '\n' << log_stream.str();
        std::abort();
    }
}
#define CHECK_TEST(...) check((__VA_ARGS__), __LINE__)

void expect(std::initializer_list<std::string> present,
            std::initializer_list<std::string> absent = {}) {
    const auto text = log_stream.str();
    for (const auto& token : present) {
        if (text.find(token) == std::string::npos) {
            std::cerr << "Missing [" << token << "] in:\n" << text;
            std::abort();
        }
    }
    for (const auto& token : absent) {
        if (text.find(token) != std::string::npos) {
            std::cerr << "Unexpected [" << token << "] in:\n" << text;
            std::abort();
        }
    }
    log_stream.str("");
    log_stream.clear();
}

struct Edge {
    int from, to;
    DEBUG_FIELDS(from, to)
};

struct Streamable {
    friend std::ostream& operator<<(std::ostream& out, const Streamable&) {
        return out << "streamed";
    }
};

void test_labels() {
    int i = 3, x = 5;
    debug::set_show_line(true);
    const auto line = __LINE__ + 1;
    debug(i, x, std::min(i, x));
    expect({"[L" + std::to_string(line) + "]", "i = 3", "x = 5", "std::min(i, x) = 3"}, {"\x1b"});

    debug::set_show_line(false);
    debug(std::string("a,b"), std::make_pair(i, x), i < x, x > i);
    expect({"\"a,b\"", "(3, 5)", "i < x = true", "x > i = true"}, {"[L"});
    debug(std::pair<int, int>{i, x}, std::array<int, 2>{31, 32}, x);
    expect({"(3, 5)", "31", "32", "5"});

    debug(std::numeric_limits<unsigned long long>::max());
    expect({"18446744073709551615"});
    debug(std::numeric_limits<long long>::min());
    expect({"-9223372036854775808"});
    debug(-LLINF);
    expect({"-LLINF = -LLINF"});
    debug::set_max_chars(6);
    debug(i);
    CHECK_TEST(log_stream.str().size() <= 7);
    expect({"i = 3"});
    debug::set_max_chars(16384);
    debug::set_color(true);
    debug(i);
    expect({"\x1b["});
    debug::set_color(false);
    debug();
    debug_line();
    debug_msg("phase-one");
    expect({"phase-one", "\n"}, {"\x1b"});
}

void test_types() {
    std::set<std::pair<int, int>> pairs{{2, 5}, {1, 6}};
    std::map<std::string, std::vector<std::optional<int>>> nested{{"key", {19, std::nullopt}}};
    std::set<int, std::greater<int>> desc{11, 13};
    std::vector<bool> flags{true, false};
    debug(pairs, nested, desc, flags);
    expect({"(1, 6)", "(2, 5)", "\"key\":", "19", "nullopt", "{13, 11}", "true", "false"});

    const int raw[] = {71, 73};
    std::string s = "a\n\"b";
    std::string_view sv = "words";
    char c = '\n';
    std::variant<int, std::string> item = "alternative";
    std::tuple<Edge, Streamable> record{{7, 9}, {}};
    debug(raw, s, sv, c, item, record);
    expect({"71", "73", "\"a\\n\\\"b\"", "\"words\"", "'\\n'", "alternative",
            "from = 7", "to = 9", "streamed"});

    std::unordered_map<int, std::deque<int>> table{{17, {103, 107}}};
    std::unordered_set<int> keys{109, 113};
    std::multiset<int> multi{127, 127};
    std::list<int> values{131};
    std::forward_list<int> forward{137};
    std::bitset<8> mask(5);
    debug(table, keys, multi, values, forward, mask);
    expect({"103", "107", "109", "113", "127", "131", "137", "00000101"});

    // Debug.hpp が INT128.hpp や modint.hpp より先でも表示できる。
    auto lo = std::numeric_limits<__int128_t>::min();
    auto hi = std::numeric_limits<__uint128_t>::max();
    std::vector<atcoder::modint998244353> mint_values{-1, 0, 1};
    debug(lo, hi, mint_values);
    expect({"-170141183460469231731687303715884105728",
            "340282366920938463463374607431768211455", "998244352"});

    std::queue<int> q;
    std::stack<int> st;
    minpq<int> pq;
    for (int v : {41, 43, 47}) {
        q.push(v);
        st.push(v);
        pq.push(v);
    }
    debug::set_expand_adapters(false);
    debug(q, st, pq);
    expect({"41", "47"});
    debug::set_expand_adapters(true);
    debug(q, st, pq);
    expect({"41", "43", "47"});
    CHECK_TEST(q.size() == 3 && q.front() == 41 && st.size() == 3 && st.top() == 47);
    CHECK_TEST(pq.size() == 3 && pq.top() == 41);
    debug::set_expand_adapters(false);

    debug::debug_print(pairs, flags);
    expect({"(2, 5)", "false"});
    debug::print_tuple(std::make_tuple(29, 37), std::index_sequence<0, 1>{});
    expect({"29", "37"});
}

void test_limits() {
    int unreachable = INF;
    long long distance = LLINF;
    debug::set_symbolic(true);
    debug(unreachable, distance);
    expect({"INF", "LLINF"});
    debug::set_symbolic(false);
    debug(unreachable, distance);
    expect({std::to_string(unreachable), std::to_string(distance)}, {"INF"});

    debug::set_precision(4);
    double value = 1.23456789;
    debug(value);
    expect({"1.23"}, {"1.23456789"});

    debug::set_max_elements(4);
    std::vector<int> large(10000, 777);
    large.front() = 221;
    large.back() = 229;
    large[5000] = 555;
    debug(large);
    CHECK_TEST(log_stream.str().size() < 256);
    expect({"221", "229"}, {"555"});
    debug::set_max_elements(64);
    const std::vector<long long> extremes{std::numeric_limits<long long>::min(), -1, 0, 1,
                                          std::numeric_limits<long long>::max()};
    debug(extremes);
    expect({"[-9223372036854775808, -1, 0, 1, 9223372036854775807]"});
    debug::set_symbolic(true);
    debug(std::vector<long long>{-LLINF, 0, INF, 1});
    expect({"[-LLINF, 0, INF, 1]"});
    debug::set_symbolic(false);

    std::vector<std::vector<std::vector<int>>> deep{{{98765}}};
    debug::set_max_depth(1);
    debug(deep);
    expect({"deep"}, {"98765"});
    debug::set_max_depth(16);
    debug(deep);
    expect({"98765"});

    debug::set_max_chars(80);
    std::string long_text(10000, 'x');
    debug(long_text);
    CHECK_TEST(log_stream.str().size() < 128);
    expect({"xxx"});
    debug::set_max_chars(4096);
    debug::set_width(8);
    debug(distance, value);
    expect({"\n  value = "});
    debug::set_width(120);
}

void test_conditions() {
    int conditions = 0, prints = 0;
    for (int i = 0; i < 3; ++i)
        debug_if(++conditions == 2, ++prints);
    CHECK_TEST(conditions == 3 && prints == 1);
    int once = 0, first = 0, periodic = 0;
    for (int i = 1; i <= 10; ++i) {
        debug_once(++once);
        debug_first(2, ++first);
        debug_every(3, ++periodic);
        CHECK_TEST(once == 1 && first == std::min(i, 2) && periodic == i / 3);
    }
    debug_once(++once);
    CHECK_TEST(once == 2);
    expect({"++once", "++first", "++periodic"});
    int a = 0, b = 0, context = 0;
    debug_assert(++a == 1);
    debug_assert_eq(++a, ++b + 1, ++context);
    debug_assert_eq(1, b);
    debug_assert_eq(std::string("hello"), "hello");
    debug_assert_eq("a", "a");
    debug_assert_eq(b, 1u);
    const int values[] = {5, 7};
    debug_assert_eq(values, (std::vector<long long>{5, 7}));
    CHECK_TEST(a == 2 && b == 1 && context == 0 && log_stream.str().empty());
}

void test_scope() {
    int v = 14, parent = 12;
    {
        debug_scope(v, parent);
        debug_timer("timer-tag");
        debug_time();
        debug_msg("inside");
        debug_time();
    }
    expect({"test_scope", "14", "12", "timer-tag", "inside", "ms"});
}

void test_views() {
    std::vector<int> a{701, 703, 705, 707};
    debug_index(a);
    expect({"0: 701", "3: 707"});
    debug_slice(a, 1, 3);
    expect({"1: 703", "2: 705"}, {"701", "707"});
    debug_slice(a, 4, 4);
    expect({}, {"707"});

    std::vector<std::vector<int>> rows{{101, 102, 103}, {104, 105, 106}};
    debug_grid(rows, 1, 2, 1, 3);
    expect({"105", "106"}, {"101", "102", "103", "104"});
    debug_grid(rows, 0, 2, 3, 6);
    expect({"[]"}, {"101", "106"});
    rows.emplace_back();
    rows.push_back({107});
    debug_grid(rows);
    expect({"101", "106", "107"});
    std::vector<std::vector<int>> empty;
    debug_grid(empty);
    Matrix<AddMulOps<int>> matrix{{811, 812}, {813, 814}};
    Grid<int> grid{{821, 822}, {823, 824}};
    debug_grid(matrix);
    debug_grid(grid);
    expect({"811", "814", "821", "824"});

    unsigned int mask = 5;
    debug_bits(mask, 8);
    expect({"00000101", "2"});
    debug_bits(0, 8);
    expect({"00000000"});
    debug_bits(-1, 8);
    expect({"11111111"});
}

int sum(int x, int y) { return x + y; }
int zero() { return 0; }

void test_library() {
    Graph<int> graph(3);
    graph.add_directed_edge(0, 1, 743);
    debug_graph(graph);
    expect({"0", "1", "743"});
    Tree<int> tree(3);
    tree.add_edge(0, 1);
    tree.add_edge(1, 2);
    tree.build();
    debug_tree(tree, 0);
    expect({"0", "1", "2"});

    Segtree<int, sum, zero> seg(std::vector<int>{101, 202, 303});
    debug_tree(seg);
    expect({"[0, 3)", "606"});
    debug(seg);
    expect({"606", "101", "303"});
    UnionFind uf(4);
    uf.merge(0, 2);
    uf.merge(1, 3);
    debug_groups(uf);
    expect({"0, 2", "1, 3"});
    CHECK_TEST(uf.component_count() == 2 && !uf.same(0, 1));

    AhoCorasick<26, 'a', true> aho(std::vector<std::string>{"ab"});
    RollingHash rh("abc");
    debug(aho, rh);
    expect({"AhoCorasick", "states=3", "RollingHash", std::to_string(rh.all_hash())});
}

void test_diff() {
    __int128_t negative = -1;
    __uint128_t maximum = ~__uint128_t(0);
    debug_diff_first(negative, maximum);
    expect({"-1 != 340282366920938463463374607431768211455"});
    debug_assert_eq(__int128_t(42), __uint128_t(42));
    std::vector<std::vector<int>> got{{100, 123}, {300, 321}};
    auto expected = got;
    expected[0][1] = 987;
    expected[1][1] = 789;
    debug_diff_first(got, expected);
    expect({"[0][1]", "123", "987"}, {"321", "789"});
    debug_diff(got, expected);
    expect({"[0][1]", "[1][1]", "123", "987", "321", "789"});
    expected = got;
    expected[0].push_back(777);
    debug_diff(got, expected);
    expect({"[0]"});
}

void test_file() {
    CHECK_TEST(!debug::set_file("."));
    const char* path = "debug-regression.txt";
    CHECK_TEST(debug::set_file(path));
    debug::set_color(true);
    debug_msg("this message should be gone after reopening the file");
    CHECK_TEST(debug::set_file(path));
    debug_msg("written-to-file");
    debug_outfile.flush();
    std::ifstream in(path);
    std::string line;
    CHECK_TEST(std::getline(in, line) && line.find("written-to-file") != std::string::npos);
    CHECK_TEST(line.find("\x1b") == std::string::npos && !std::getline(in, line));
    debug::set_output(std::cerr);
}
} // namespace

int main(int argc, char** argv) {
    debug::set_color(false);
    if (argc == 2) {
        debug::set_output(std::cerr);
        if (std::string_view(argv[1]) == "assert")
            debug_assert(false, "failure-assert");
        if (std::string_view(argv[1]) == "eq")
            debug_assert_eq(123, 456, "failure-eq");
        return 0;
    }
    debug::set_output(log_stream);
    test_labels();
    test_types();
    test_limits();
    test_conditions();
    test_scope();
    test_views();
    test_library();
    test_diff();
    test_file();
}
