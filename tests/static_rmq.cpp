#include "../DataStructure/StaticRMQ.hpp"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cmath>
#include <numeric>
#include <random>
#include <vector>

using namespace std;

template<int B = 64, class S>
void check_all(const vector<S>& a) {
    StaticRMQ<S, B> rmq(a);
    const int n = static_cast<int>(a.size());
    assert(rmq.size() == n && rmq.empty() == a.empty());
    for (int l = 0; l < n; ++l) {
        assert(rmq.get(l) == a[l]);
        int p = l;
        for (int r = l + 1; r <= n; ++r) {
            if (a[r - 1] < a[p]) p = r - 1;
            assert(rmq.argmin(l, r) == p);
            assert(rmq.prod(l, r) == a[p]);
        }
    }
    if (n) assert(rmq.all_prod() == *min_element(a.begin(), a.end()));
}

// 比較上は同値でも戻り値で区別できる型。デフォルト構築・代入は不可。
struct Tagged {
    int key, id;
    Tagged(int key, int id) : key(key), id(id) {}
    Tagged(const Tagged&) = default;
    Tagged& operator=(const Tagged&) = delete;
    bool operator<(const Tagged& y) const { return key < y.key; }
    bool operator==(const Tagged& y) const { return key == y.key && id == y.id; }
};

int main() {
    mt19937 rng(8954);
    StaticRMQ<int> rmq;
    assert(rmq.empty() && rmq.size() == 0);
    for (int bits = 0; bits < 256; ++bits) {
        vector<int> a(8);
        for (int i = 0; i < 8; ++i) a[i] = (bits >> i) & 1;
        check_all(a);
    }
    for (int n : {0, 1, 8, 9, 63, 64, 65, 127, 128, 129, 191, 192, 193, 255, 256, 257, 519}) {
        vector<int> a(n, -2);
        check_all(a);
        iota(a.begin(), a.end(), -n);
        check_all(a);
        reverse(a.begin(), a.end());
        check_all(a);
        for (int& v : a) v = int(rng() % 13) - 6;
        check_all(a);
    }
    check_all(vector<long long>{LLONG_MAX, LLONG_MIN, 0, LLONG_MIN, 5});
    vector<Tagged> tagged;
    vector<bool> bits;
    for (int i = 0; i < 517; ++i) {
        tagged.emplace_back(rng() % 19, i);
        bits.push_back(i % 7 != 0);
    }
    check_all(tagged);
    check_all<8>(tagged);
    check_all<256>(tagged);
    // 幅の上限で相対位置 255 を使い、端と中央のどちらにも同値最小を置く。
    vector<int> ends(769, 1);
    ends[255] = ends[511] = ends[767] = 0;
    check_all<8>(ends);
    check_all<16>(ends);
    check_all<32>(ends);
    check_all<128>(ends);
    check_all<256>(ends);
    check_all(bits);
    vector<double> zeros(325, 1.0);
    zeros[100] = -0.0;
    zeros[134] = 0.0;
    StaticRMQ<double> fp(zeros);
    assert(fp.argmin(0, 325) == 100 && signbit(fp.all_prod()));

    for (int n : {65537, 63, 64, 65, 0, 129, 500000, 2}) {
        vector<int> a(n);
        for (int& v : a) v = int(rng() % 10007);
        rmq.build(a);
        assert(rmq.size() == n && rmq.empty() == a.empty());
        if (!n) continue;
        for (int q = 0; q < 200; ++q) {
            int l = rng() % n, r = rng() % n;
            if (l > r) swap(l, r);
            ++r;
            auto p = min_element(a.begin() + l, a.begin() + r);
            assert(rmq.argmin(l, r) == p - a.begin() && rmq.prod(l, r) == *p);
        }
        auto copy = rmq;
        rmq.build({});
        assert(rmq.empty() && copy.all_prod() == *min_element(a.begin(), a.end()));
    }
}
