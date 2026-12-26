#include "../Algorithm/Inversion.hpp"
#include "../Algorithm/MonotonicStack.hpp"
#include "../Algorithm/RunLengthEncoding.hpp"
#include "../Algorithm/SlidingWindow.hpp"
#include "../DataStructure/SparseTable.hpp"
#include <algorithm>
#include <cassert>
#include <climits>
#include <numeric>
#include <random>
#include <string>
using namespace std;

int choose_left(int a, int) { return a; }
int gcd_op(int a, int b) { return gcd(a, b); }

struct Key {
    int value;
    explicit Key(int x) : value(x) {}
    Key& operator=(const Key&) = delete;
    bool operator<(const Key& rhs) const { return value < rhs.value; }
};

void check_sparse_table() {
    SparseTable<Key> keys({Key(4), Key(1), Key(3)});
    assert(keys.prod(0, 3).value == 1);
    SparseTable<bool> bits({true, false, true});
    assert(!bits.all_prod() && bits.prod(2, 3));

    SparseTable<int> saved;
    {
        SparseTable<int> tmp({5, 8, 2, 6, 9});
        saved = tmp;
        tmp.build({7, 9});
        assert(tmp.all_prod() == 7);
    }
    assert(saved.get(0) == 5 && saved.prod(1, 5) == 2);

    std::mt19937 gen(622);
    SparseTable<int> st;
    for (int n : {0, 1, 2, 7, 15, 16, 17, 63, 64, 65, 511, 512, 513, 1, 0}) {
        vector<int> a(n);
        for (int& x : a) x = int(gen() % 1001) - 500;
        st.build(a);
        assert(st.size() == n && st.empty() == (n == 0));
        for (int l = 0; l < n; ++l) {
            assert(st.get(l) == a[l]);
            int x = a[l];
            for (int r = l + 1; r <= n; ++r) {
                x = min(x, a[r - 1]);
                assert(st.prod(l, r) == x);
            }
        }
    }
}

template<class T>
void check_compression(vector<T> a) {
    auto sorted = a;
    sort(sorted.begin(), sorted.end());
    sorted.erase(unique(sorted.begin(), sorted.end()), sorted.end());
    auto [ids, values] = compress_with_values(a);
    assert(sorted == values && ids == compress(a));
    Compression c(a);
    assert(c.values() == values && c.encode(a) == ids && c.decode(ids) == a);
    for (size_t i = 0; i < a.size(); ++i) {
        assert(ids[i] == lower_bound(sorted.begin(), sorted.end(), a[i]) - sorted.begin());
        assert(c[ids[i]] == a[i] && c.contains(a[i]));
    }
}

void check_array(const vector<int>& a) {
    int n = int(a.size());
    check_compression(a);
    auto runs = run_length_encode(a);
    assert(run_length_decode(runs) == a);
    int pos = 0;
    for_each_run(a, [&](int x, int l, int r) {
        assert(l == pos && l < r && a[l] == x && (r == n || a[r] != x));
        pos = r;
    });
    assert(pos == n);
    auto inv = inversion_counts(a);
    vector<int> gl(n), sr(n);
    long long total = 0;
    for (int i = 0; i < n; ++i) for (int j = 0; j < i; ++j) if (a[i] < a[j]) {
        ++gl[i]; ++sr[j]; ++total;
    }
    assert(total == inversion_count(a) && inv.total == total);
    assert(gl == inv.greater_left && sr == inv.smaller_right);
    auto rotations = rotation_inversions(a);
    auto b = a;
    for (int i = 0; i < n; ++i) {
        assert(rotations[i] == inversion_count(b));
        rotate(b.begin(), b.begin() + 1, b.end());
    }
    reverse(b.begin(), b.end());
    auto tmp = a;
    long long swaps = 0;
    for (int i = 0; i < n; ++i) {
        int p = int(find(tmp.begin() + i, tmp.end(), b[i]) - tmp.begin());
        swaps += p - i;
        for (; p > i; --p) swap(tmp[p], tmp[p - 1]);
    }
    assert(min_adjacent_swaps(a, b) == swaps);
    for (bool strict : {false, true}) {
        auto pl = prev_smaller(a, strict), pr = next_smaller(a, strict);
        auto glt = prev_greater(a, strict), gr = next_greater(a, strict);
        for (int i = 0; i < n; ++i) {
            auto scan = [&](int step, bool small) {
                int j = i + step;
                while (0 <= j && j < n) {
                    if (small ? a[j] < a[i] : a[j] > a[i]) break;
                    if (!strict && a[i] == a[j]) break;
                    j += step;
                }
                return j;
            };
            assert(pl[i] == scan(-1, true) && pr[i] == scan(1, true));
            assert(glt[i] == scan(-1, false) && gr[i] == scan(1, false));
        }
    }
    SparseTable<int> st(a);
    SparseTable<int, choose_left> first(a);
    auto abs_a = a;
    for (int& v : abs_a) v = abs(v);
    SparseTable<int, gcd_op> g(abs_a);
    assert(st.empty() == a.empty() && st.size() == n);
    for (bool left : {true, false}) {
        vector<long long> lo(n), hi(n);
        long long sum_lo = 0, sum_hi = 0;
        for (int k = 1; k <= n + 1; ++k) {
            auto x = sliding_argmin(a, k, left), y = sliding_argmax(a, k, left);
            auto lx = sliding_min(a, k), ly = sliding_max(a, k);
            assert(int(x.size()) == n - k + 1 && y.size() == x.size());
            for (int i = 0; i + k <= n; ++i) {
                int p = i, q = i, d = 0;
                for (int j = i; j < i + k; ++j) {
                    if (a[j] < a[p] || (!left && a[j] == a[p])) p = j;
                    if (a[j] > a[q] || (!left && a[j] == a[q])) q = j;
                    d = gcd(d, a[j]);
                }
                ++lo[p]; ++hi[q]; sum_lo += a[p]; sum_hi += a[q];
                assert(p == x[i] && q == y[i] && lx[i] == a[p] && ly[i] == a[q]);
                assert(st.prod(i, i + k) == a[p] && first.prod(i, i + k) == a[i]);
                assert(g.prod(i, i + k) == d);
            }
        }
        assert(lo == subarray_min_counts(a, left) && hi == subarray_max_counts(a, left));
        assert(sum_lo == subarray_min_sum(a) && sum_hi == subarray_max_sum<__int128>(a));
    }
}

int main() {
    check_sparse_table();
    mt19937_64 rng(415927);
    check_compression(vector<long long>{LLONG_MAX, LLONG_MIN, -1, 0, 0});
    check_compression(vector<string>{"foo", "bar", "foo", ""});
    check_compression(vector<bool>{true, false, true});
    for (int bits : {6, 24, 48, 64}) {
        vector<long long> v(10000);
        for (auto& x : v) x = static_cast<long long>(rng() >> (64 - bits));
        check_compression(v);
        check_compression(vector<unsigned long long>(v.begin(), v.end()));
    }
    Compression c(vector<int>{1, 1, 3}, vector<int>{7, 5, 5}, vector<int>{-1, 3});
    assert(c.size() == 5 && c.index(4) == -1 && c.upper_bound(3) == 3 && c.lower_bound(4) == 3);
    assert(c.index(8) == -1 && c.index(-2) == -1 && c.encode({7, 2}) == vector<int>({4, -1}));
    string s = "aaabbc";
    assert(run_length_decode(run_length_encode(s)) == s);
    assert(min_adjacent_swaps(s, string("baaabc")) == 3);
    assert(min_adjacent_swaps(s, string("bbbbbc")) == -1);
    assert(min_adjacent_swaps(s, string("b")) == -1);
    for (int n = 0, limit = 1; n <= 7; ++n, limit *= 3) {
        for (int mask = 0; mask < limit; ++mask) {
            vector<int> a(n);
            int x = mask;
            for (auto& v : a) { v = x % 3 - 1; x /= 3; }
            check_array(a);
        }
    }
    for (int q = 0; q < 150; ++q) {
        vector<int> a(rng() % 40 + 1);
        for (auto& v : a) v = int(rng() % 100) - 60;
        check_array(a);
    }
    for (int k : {1, 2, 5, 512, 1024, 1025, 2048, 2049}) {
        vector<int> asc(2048);
        iota(asc.begin(), asc.end(), -1024);
        auto lo = sliding_argmin(asc, k), hi = sliding_argmax(asc, k);
        for (int i = 0; i + k <= 2048; ++i) assert(lo[i] == i && hi[i] == i + k - 1);
    }
    vector<long long> cancel{-LLONG_MAX, LLONG_MAX};
    assert(subarray_min_sum(cancel) == -LLONG_MAX && subarray_max_sum(cancel) == LLONG_MAX);
    vector<int> rev(100000);
    iota(rev.rbegin(), rev.rend(), 0);
    assert(inversion_count(rev) == 4999950000LL);
    assert(subarray_max_sum<__int128>(vector<long long>(100000, LLONG_MAX)) ==
        __int128(LLONG_MAX) * 5000050000LL);
    vector<int> fenwick_sizes(120);
    iota(fenwick_sizes.begin(), fenwick_sizes.end(), 0);
    fenwick_sizes.insert(fenwick_sizes.end(), {1023, 1024, 1025, 2047, 2048, 2049});
    for (int n : fenwick_sizes) {
        vector<long long> a(n);
        for (auto& x : a) x = rng() % 13;
        FenwickTree bit(a);
        RangeAddFenwick range(a);
        for (int q = 0; q < 300; ++q) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            if (l < n && q % 3 == 0) {
                a[l] = rng() % 100;
                range.set(l, a[l]); bit.set(l, a[l]);
            } else {
                int x = rng() % 6;
                range.add(l, r, x);
                for (int i = l; i < r; ++i) { a[i] += x; bit.add(i, x); }
            }
            auto sum = accumulate(a.begin() + l, a.begin() + r, 0LL);
            assert(sum == bit.sum(l, r) && sum == range.sum(l, r));
            assert(bit.to_vector() == a);
            if (l < n) assert(bit.get(l) == a[l] && range.get(l) == a[l]);
            vector<long long> pref(n);
            partial_sum(a.begin(), a.end(), pref.begin());
            long long target = static_cast<long long>(rng() % (bit.all_sum() + 4)) - 1;
            assert(bit.lower_bound(target) == lower_bound(pref.begin(), pref.end(), target) - pref.begin());
            assert(bit.upper_bound(target) == upper_bound(pref.begin(), pref.end(), target) - pref.begin());
        }
    }
    // 左右の接頭辞で共有する巨大な項を足し引きすると丸めで値が失われる。
    vector<double> real(1027, 1.0);
    real[0] = 1e20;
    FenwickTree decimals(real);
    assert(decimals.sum(1025, 1027) == 2.0);
    const __int128 wide = __int128(1) << 126;
    RangeAddFenwick<__int128> huge(vector<__int128>{-wide, wide});
    assert(huge.all_sum() == 0 && huge.get(0) == -wide && huge.get(1) == wide);
    {
        vector<__int128> a128(2050, 0);
        a128[0] = -wide;
        a128[1024] = wide;
        a128[2049] = 7;
        FenwickTree<__int128> ft128(a128);
        assert(ft128.get(1024) == wide && ft128.sum(1024, 2050) == wide + 7);
        ft128.add(1024, -wide);
        assert(ft128.get(1024) == 0 && ft128.all_sum() == -wide + 7);
        a128[1024] = 0;
        assert(ft128.to_vector() == a128);

        vector<unsigned __int128> u128(2050, 1);
        u128[1024] = static_cast<unsigned __int128>(1) << 127;
        FenwickTree<unsigned __int128> uft128(u128);
        assert(uft128.get(1024) == u128[1024] && uft128.sum(1024, 1026) == u128[1024] + 1);
        assert(uft128.to_vector() == u128);

        SparseTable<__int128> st128({wide, -wide, 5, -wide + 1});
        auto st128_copy = st128;
        st128.build({3, 2});
        assert(st128.all_prod() == 2);
        assert(st128_copy.get(0) == wide && st128_copy.prod(0, 2) == -wide && st128_copy.prod(2, 4) == -wide + 1);

        SparseTable<unsigned __int128> ust128({u128[1024], 42, 100});
        assert(ust128.prod(0, 2) == 42 && ust128.all_prod() == 42);
    }
    RangeAddFenwick<long long> limits(vector<long long>{LLONG_MIN, LLONG_MAX});
    assert(limits.all_sum() == -1);
    limits.add(0, 1, 3);
    assert(limits.get(0) == LLONG_MIN + 3 && limits.all_sum() == 2);
}
