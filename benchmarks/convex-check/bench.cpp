// g++ -std=c++17 -O3 -DNDEBUG -I. benchmarks/slope_trick.cpp -o bench && ./bench
#include "DataStructure/SlopeTrick.hpp"
#include "benchmarks/convex-check/A.hpp"
#include "benchmarks/convex-check/C.hpp"
#include "benchmarks/convex-check/D.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <functional>
#include <iomanip>
#include <iostream>
#include <queue>
#include <random>
#include <vector>

using namespace std;
using T = long long;
constexpr int n = 200000, trials = 7;

template<class C>
struct Queue : priority_queue<T, vector<T>, C> {
    void reserve(size_t m) { this->c.reserve(m); }
    void clear() { this->c.clear(); }
};

// 基準側も区間内なら pop を省略し、絶対値の追加を 1 回の分岐で処理する。
struct Reference {
    Queue<less<T>> l;
    Queue<greater<T>> r;
    T dl = 0, dr = 0, value = 0;

    void reserve(size_t m) { l.reserve(m); r.reserve(m); }
    void shift(T a, T b) { dl += a; dr += b; }
    void prefix_min() { r.clear(); dr = 0; }
    T min_value() const { return value; }
    void add_a_minus_x(T x) {
        if (!r.empty() && x > r.top() + dr) {
            const T y = r.top() + dr;
            value += x - y;
            r.pop();
            r.push(x - dr);
            x = y;
        }
        l.push(x - dl);
    }
    void add_x_minus_a(T x) {
        if (!l.empty() && x < l.top() + dl) {
            const T y = l.top() + dl;
            value += y - x;
            l.pop();
            l.push(x - dl);
            x = y;
        }
        r.push(x - dr);
    }
    void add_abs(T x) {
        if (!l.empty() && x < l.top() + dl) {
            const T y = l.top() + dl;
            value += y - x;
            l.pop();
            l.push(x - dl);
            l.push(x - dl);
            r.push(y - dr);
        } else if (!r.empty() && x > r.top() + dr) {
            const T y = r.top() + dr;
            value += x - y;
            r.pop();
            r.push(x - dr);
            r.push(x - dr);
            l.push(y - dl);
        } else {
            l.push(x - dl);
            r.push(x - dr);
        }
    }
};

template<int Mode, class F>
double run(const vector<T>& a, vector<T>& out) {
    F f;
    f.reserve(a.size());
    using Clock = chrono::steady_clock;
    const auto start = Clock::now();
    if constexpr(Mode==4) {
        for(auto x:a) f.add_x_minus_a(x);
        for(size_t i=0;i<a.size();++i) {
            f.add_a_minus_x(1000000001);
            f.suffix_min();
            out[i]=f.min_value()+f.argmin().second.value_or(0);
        }
    } else for (size_t i = 0; i < a.size(); ++i) {
        if constexpr (Mode == 1) f.shift(-5, 5);
        if constexpr (Mode == 2) f.prefix_min();
        if constexpr (Mode == 3) {
            f.shift(-5, 5);
            if (a[i] % 2) f.add_a_minus_x(a[i]);
            else f.add_x_minus_a(a[i]);
        } else {
            f.add_abs(a[i]);
        }
        out[i] = f.min_value();
    }
    return chrono::duration<double, milli>(Clock::now() - start).count();
}

template<int Mode>
void bench(const char* name, const vector<T>& a) {
    constexpr int K=4;
    vector<T> ans[K];
    for(auto& z: ans)z.resize(n);
    vector<double> ms[K];
    for(int t=0;t<=12;t++){
        for(int j=0;j<K;j++){
            int k = (t+j)%K;
            double dt = 0;
            switch(k){
                case 0: dt=run<Mode,SlopeTrick<>>(a,ans[k]);break;
                case 1: dt=run<Mode,SlopeA<>>(a,ans[k]);break;
case 2: dt=run<Mode,SlopeC<>>(a,ans[k]);break;
case 3: dt=run<Mode,SlopeD<>>(a,ans[k]);break;
            }
            if(t)ms[k].push_back(dt);
        }
        for(int j=1;j<K;j++) if(ans[0]!=ans[j])abort();
    }
    cout << "BENCH " << name;
    for (auto& v : ms) {
        sort(v.begin(), v.end());
        cout << ',' << v[6];
    }
    cout << '\n';
}

int main() {
    mt19937 rng(73027);
    vector<T> a(n);
    for (auto& x : a) x = T(rng() % 2000001) - 1000000;
    cout << "case,priority_queue_ms,library_ms\n" << fixed << setprecision(3);
    bench<0>("abs", a);
    bench<1>("shift_abs", a);
    bench<2>("prefix_abs", a);
    bench<3>("shift_hinge", a);
    sort(a.begin(), a.end());
    bench<0>("ascending", a);
    bench<4>("ordered", a);
    for (int i=0; i<n; ++i) a[i]=i;
    bench<4>("unique", a);
    for (int i=0; i<n; ++i) a[i]=i/32;
    bench<4>("runs", a);
    for (auto& x : a) x = rng() % 16;
    bench<0>("duplicates", a);
}
