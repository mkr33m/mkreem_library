#include "../DataStructure/NDArray.hpp"

#include <climits>
#include <cstdlib>
#include <memory>
#include <numeric>
#include <random>
#include <string>

namespace {

void check(bool ok) {
    if (!ok) std::abort();
}

template <class F>
void check_length_error(F make) {
    try {
        make();
        std::abort();
    } catch (const std::length_error&) {}
}

void boundaries() {
    Array2D<int> a;
    check(a.empty() && a.size() == 0 && a.size(0) == 0 && a.size(1) == 0);
    Array2D<int> b(0, 5), c(3, 0);
    check(b.size(1) == 5 && b.column(4).empty());
    check(c.size(0) == 3 && c.row(2).empty() && c.row(2).begin() == c.row(2).end());
    ArrayND<int, 4> empty(INT_MAX, INT_MAX, INT_MAX, 0);
    check(empty.empty() && empty.size(1) == INT_MAX);
    check_length_error([] { Array2D<int> x(-1, 0); });
    check_length_error([] { Array2D<int> x(0, -1, 3); });
    check_length_error([] { Array2D<int> x({0, -1}); });
    check_length_error([] { Array2D<int> x(0, 1ULL + INT_MAX); });
    check_length_error([] { Array2D<int> x(0, ULLONG_MAX, -1); });
    check_length_error([] { Array3D<unsigned char> x(INT_MAX, INT_MAX, 9); });
    check_length_error([] { Array2D<long long> x({INT_MAX, INT_MAX}, 0); });
    ArrayND<int, 1> one({4});
    ArrayND<int, 1> init(4, 19);
    check(one(3) == 0 && init[3] == 19 && one.position(2)[0] == 2);
    Array3D<int> from_shape({2, 3, 4});
    Array3D<int> from_values{2, 3, 4, -2};
    check(from_shape.shape() == from_values.shape());
    check(from_shape(1, 2, 3) == 0 && from_values(1, 2, 3) == -2);
}

struct Element {
    int value;
    explicit Element(int x) : value(x) {}
    Element(const Element& other) : value(other.value) {
        if (value < 0) throw std::runtime_error("copy");
    }
};

void ownership() {
    using Table = Array2D<std::string>;
    static_assert(std::is_nothrow_move_constructible_v<Table>);
    static_assert(std::is_nothrow_move_assignable_v<Table>);
    Table a({2, 3}, "hi");
    const auto& ca = a;
    static_assert(std::is_same_v<decltype(ca.data()), const std::string*>);
    static_assert(std::is_same_v<decltype(ca(0, 0)), const std::string&>);
    static_assert(std::is_same_v<decltype(ca.row(0)[0]), const std::string&>);
    static_assert(std::is_same_v<decltype(ca[0]), const std::string&>);
    auto saved = a.row(1);
    saved[2] = "xyz";
    check(ca.row(1).data() == ca.data() + 3 && ca[5] == "xyz");
    auto col = ca.column(2);
    col[1].clear();
    check(ca(1, 2) == "xyz");
    Table b = a;
    b.fill("b");
    check(a[0] == "hi" && b[5] == "b");
    auto* ptr = a.data();
    Table c = std::move(a);
    check(a.empty() && a.shape() == Table::shape_type{} && c.data() == ptr);
    b = std::move(c);
    check(c.empty() && c.size(1) == 0 && b.data() == ptr && saved[2] == "xyz");
    a = b;
    b.swap(c);
    check(b.empty() && a[5] == c[5] && a.data() != c.data());
    auto& alias = a;
    a = alias;
    a = std::move(alias);
    check(a[5] == "xyz");
    Array2D<std::unique_ptr<int>> p(2, 3);
    p(1, 0) = std::make_unique<int>(7);
    auto q = std::move(p);
    check(p.empty() && *q[3] == 7);
    Array2D<Element> x(1, 2, Element(11)), y(3, 4, Element(9));
    y[2].value = -1;
    try {
        x = y;
        std::abort();
    } catch (const std::runtime_error&) {}
    check(x.size(0) == 1 && x.size(1) == 2 && x[1].value == 11);
}

void random_tables(std::mt19937& rng) {
    for (int t = 0; t < 1000; ++t) {
        const int h = rng() % 20, w = rng() % 20;
        Array2D<int> a(h, std::size_t(w), -1);
        std::vector<std::vector<int>> b(h, std::vector<int>(w, -1));
        for (int i = 0; i < h; ++i) {
            check(a.row(i).size() == std::size_t(w));
            for (int j = 0; j < w; ++j) {
                check(a(i, j) == -1);
                auto& x = rng() % 2 ? a(i, j) : a.row(i)[j];
                x = b[i][j] = int(rng() % 10000);
            }
        }
        for (int j = 0; j < w; ++j) {
            auto col = a.column(j);
            for (int i = 0; i < h; ++i) check(col[i] == b[i][j]);
        }
    }
}

template <std::size_t D>
void random_layout(std::mt19937& rng) {
    using A = ArrayND<int, D>;
    for (int t = 0; t < 300; ++t) {
        typename A::shape_type shape{}, pos{};
        std::size_t n = 1;
        for (int& len : shape) {
            len = 1 + rng() % (D > 5 ? 3 : 6);
            n *= len;
        }
        A a(shape);
        check(a.size() == n && a.shape() == shape);
        std::iota(a.begin(), a.end(), 0);
        const A& b = a;
        // 桁上がりで座標を列挙し、除算・剰余を用いた逆変換と独立に照合。
        for (std::size_t k = 0; k < n; ++k) {
            check(b.position(k) == pos && b.index(pos) == k && b(pos) == int(k));
            check(&a(pos) == a.data() + k && &b[k] == &a(pos));
            std::apply([&](auto... x) { check(b.index(x...) == k && &a(x...) == &b[k]); }, pos);
            for (std::size_t i = D; i > 0; --i) {
                if (++pos[i - 1] < shape[i - 1]) break;
                pos[i - 1] = 0;
            }
        }
        a.fill(7);
        check(std::accumulate(b.begin(), b.end(), std::size_t(0)) == 7 * n);
    }
}

} // namespace

int main() {
    boundaries();
    ownership();
    std::mt19937 rng(423815);
    random_tables(rng);
    random_layout<1>(rng);
    random_layout<2>(rng);
    random_layout<3>(rng);
    random_layout<4>(rng);
    random_layout<6>(rng);
    random_layout<9>(rng);
}
