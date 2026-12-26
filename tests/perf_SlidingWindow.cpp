#include "../Algorithm/SlidingWindow.hpp"
#include <array>
#include <cassert>
#include <climits>
#include <deque>
#include <limits>
#include <random>
#include <string>
#include <vector>

namespace {
// int に変換する前と後で大小関係が逆になるプロキシ。
struct Reversed : std::array<int, 5> {
    struct Ref {
        int v;
        operator int() const { return v; }
        bool operator<(Ref rhs) const { return v > rhs.v; }
        bool operator>(Ref rhs) const { return v < rhs.v; }
    };
    Ref operator[](std::size_t i) const { return {data()[i]}; }
};

template<class A>
void check(const A& a, int k) {
    const int n = int(a.size()), count = k > n ? 0 : n - k + 1;
    for (bool left : {true, false}) {
        const auto lo = sliding_argmin(a, k, left);
        const auto hi = sliding_argmax(a, k, left);
        assert(int(lo.size()) == count && int(hi.size()) == count);
        for (int i = 0; i < count; ++i) {
            int p = i, q = i;
            for (int j = i + 1; j < i + k; ++j) {
                if (a[j] < a[p] || (!left && a[j] == a[p])) p = j;
                if (a[j] > a[q] || (!left && a[j] == a[q])) q = j;
            }
            assert(lo[i] == p && hi[i] == q);
        }
    }
}

void check_nan() {
    // NaN の結果は仕様上不定だが、従来のキューの比較順を保つ。
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const std::vector<double> a{0, 1, nan, 1, 0}, b{1, 0, nan, 0, 1};
    for (bool left : {true, false}) {
        const std::vector<int> single{0, 1, 2, 3, 4};
        const std::vector<int> near = left ? std::vector<int>{0, 1} : std::vector<int>{3, 4};
        const std::vector<int> full{left ? 0 : 4};
        assert(sliding_argmin(a, 1, left) == single && sliding_argmax(b, 1, left) == single);
        assert(sliding_argmin(a, 4, left) == near && sliding_argmax(b, 4, left) == near);
        assert(sliding_argmin(a, 5, left) == full && sliding_argmax(b, 5, left) == full);
    }
}
} // namespace

int main() {
    check_nan();
    for (int n = 0, limit = 1; n <= 8; ++n, limit *= 3) {
        for (int mask = 0; mask < limit; ++mask) {
            std::vector<int> a(n);
            int x = mask;
            for (int& v : a) { v = x % 3 - 1; x /= 3; }
            for (int k = 1; k <= n + 1; ++k) check(a, k);
        }
    }
    std::mt19937 rng(817);
    constexpr int n = 100003;
    std::vector<long long> a(n);
    for (auto& v : a) v = (rng() & 1) ? LLONG_MIN : LLONG_MAX;
    for (int k : {1, 2, 7, n - 3, n - 1, n, n + 1, INT_MAX}) check(a, k);
    const std::vector<int> equal(n, 4);
    for (int k : {1, 2, 31, 1024, n / 2, n / 2 + 1, n - 1, n}) {
        const auto l = sliding_argmin(equal, k), r = sliding_argmin(equal, k, false);
        assert(l == sliding_argmax(equal, k) && r == sliding_argmax(equal, k, false));
        assert(int(l.size()) == n - k + 1 && l.size() == r.size());
        for (int i = 0; i <= n - k; ++i) assert(l[i] == i && r[i] == i + k - 1);
    }
    for (int k = 1; k <= 9; ++k) {
        check(Reversed{{4, 1, 3, 1, 4}}, k);
        check(std::deque<unsigned>{UINT_MAX, 0, 8, 8, 0, 7, 0, UINT_MAX}, k);
        check(std::array<double, 6>{-0., 0., 0., 0., -0., -0.}, k);
        check(std::vector<bool>{false, true, false, false, true}, k);
        check(std::string("abbabaab"), k);
        check(std::vector<std::string>{"z", "a", "a", "z", "z"}, k);
    }
}
