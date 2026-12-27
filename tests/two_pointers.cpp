#include "../Algorithm/TwoPointers.hpp"
#include "../DataStructure/SWAG.hpp"
#include <cstdlib>
#include <deque>
#include <iostream>
#include <random>
#include <set>
#include <string>

using namespace std;

static void check(bool ok) {
    if (!ok) abort();
}

// 各区間を独立に検査する。空区間、答えなし、同点の選び方も照合する。
static void sums(const vector<int>& a, int bound, bool circular) {
    int n = int(a.size());
    vector<int> hi(n), lo(n, -1);
    long long count = 0;
    pair<int, int> longest{-1, -1}, shortest{-1, -1};
    for (int l = 0; l < n; ++l) {
        hi[l] = l;
        int sum = 0;
        for (int r = l + 1; r <= (circular ? l + n : n); ++r) {
            sum += a[(r - 1) % n];
            if (sum <= bound) {
                ++count;
                hi[l] = r;
                if (longest.second - longest.first < r - l) longest = {l, r};
            }
            if (sum >= bound) {
                if (lo[l] == -1) lo[l] = r;
                if (shortest.first < 0 || shortest.second - shortest.first > r - l)
                    shortest = {l, r};
            }
        }
    }
    check(count_subarrays(hi) == count);
    check(longest_subarray(hi) == longest);
    check(shortest_subarray(lo) == shortest);

    int value = 0, adds = 0, checks = 0;
    deque<int> window;
    auto valid_index = [&](int i) {
        check(0 <= i && i < n && int(window.size()) < n);
        if (!window.empty()) check(i == (window.back() + 1) % n);
    };
    auto add = [&](int i) {
        valid_index(i);
        ++adds;
        window.push_back(i);
        value += a[i];
    };
    auto remove = [&](int i) {
        check(!window.empty() && window.front() == i);
        window.pop_front();
        value -= a[i];
    };
    auto can_add = [&](int i) {
        ++checks;
        valid_index(i);
        return value + a[i] <= bound;
    };
    auto ok = [&] {
        ++checks;
        check(!window.empty());
        return value >= bound;
    };
    auto clean = [&] {
        check(value == 0 && window.empty());
        check(adds <= (circular ? 2 : 1) * n && checks <= adds + n);
        adds = checks = 0;
    };
    check(max_right_all(n, can_add, add, remove, circular) == hi);
    clean();
    check(min_right_all(n, ok, add, remove, circular) == lo);
    clean();
    check(count_subarrays(n, can_add, add, remove, circular) == count);
    clean();
    check(longest_subarray(n, can_add, add, remove, circular) == longest);
    clean();
    check(shortest_subarray(n, ok, add, remove, circular) == shortest);
    clean();
}

template<class Sequence>
static void grouped(const Sequence& a, int k) {
    int n = int(a.size());
    vector<int> kinds(n), distinct(n);
    for (int l = 0; l < n; ++l) {
        set<typename Sequence::value_type> seen;
        kinds[l] = distinct[l] = l;
        for (int r = l; r < n; ++r) {
            seen.insert(a[r]);
            if (int(seen.size()) <= k) kinds[l] = r + 1;
            if (int(seen.size()) == r + 1 - l) distinct[l] = r + 1;
        }
    }
    check(max_right_at_most_k(a, k) == kinds);
    check(max_right_distinct(a) == distinct);
}

static string nil() { return {}; }
static string cat(const string& l, const string& r) { return l + r; }

// 非可換な積をキューで管理し、"ab" を含まない最長 / 含む最短の区間を探す。
static void products(const string& s, bool circular) {
    int n = int(s.size());
    SWAG<string, cat, nil> q;
    auto add = [&](int i) { q.push(s.substr(i, 1)); };
    auto remove = [&](int) { q.pop(); };
    auto can_add = [&](int i) { return (q.prod() + s[i]).find("ab") == string::npos; };
    auto ok = [&] { return q.prod().find("ab") != string::npos; };
    auto hi = max_right_all(n, can_add, add, remove, circular);
    check(q.empty());
    auto lo = min_right_all(n, ok, add, remove, circular);
    check(q.empty());
    string t = circular ? s + s : s;
    for (int l = 0; l < n; ++l) {
        int end = circular ? l + n : n;
        auto p = t.find("ab", l);
        if (p == string::npos || int(p) + 2 > end) check(hi[l] == end && lo[l] == -1);
        else check(hi[l] == int(p) + 1 && lo[l] == int(p) + 2);
    }
}

int main() {
    for (bool circular : {false, true}) {
        sums({}, 0, circular);
        sums({7}, 0, circular);
        sums({7}, 7, circular);
        sums({0, 0, 0}, 0, circular);
        sums({1, 9, 0, 9, 1}, 2, circular);
        sums({2, 1, 3, 4}, 11, circular);
        products("ba", circular);
    }
    grouped(vector<bool>{false, true, true, false}, 1);
    grouped(vector<string>{"z", "a", "b", "a"}, 2);
    grouped(string("\0\xff\0", 3), 1);
    check(max_right_distinct("abca") == vector<int>({3, 4, 4, 4}));
    mt19937 rng(722321);
    for (int trial = 0; trial < 5000; ++trial) {
        int n = int(rng() % 30);
        vector<int> a(n);
        vector<long long> b(n);
        string s(n, 'a');
        for (int i = 0; i < n; ++i) {
            a[i] = int(rng() % 8);
            b[i] = (a[i] - 4) * 1000000000000000000LL;
            s[i] += a[i] % 3;
        }
        int k = int(rng() % 10);
        grouped(b, k);
        grouped(s, k);
        int threshold = int(rng() % (6 * n + 1));
        for (bool circular : {false, true}) {
            sums(a, threshold, circular);
            products(s, circular);
        }
    }
    constexpr int n = 100000;
    int size = 0;
    auto can_add = [](int) { return true; };
    auto add = [&](int) { ++size; };
    auto remove = [&](int) { --size; };
    check(count_subarrays(n, can_add, add, remove) == 1LL * n * (n + 1) / 2 && size == 0);
    check(count_subarrays(n, can_add, add, remove, true) == 1LL * n * n && size == 0);
    vector<int> same(n, 9);
    check(count_subarrays(max_right_at_most_k(same, 1)) == 1LL * n * (n + 1) / 2);
    check(count_subarrays(max_right_distinct(same)) == n);
    cout << "two pointers OK\n";
}
