// g++ -std=c++17 -O3 -DNDEBUG -I. benchmarks/slope_trick.cpp -o bench && ./bench
#include "DataStructure/SlopeTrick.hpp"
#include "T0.hpp"
#include "T1.hpp"
#include "T2.hpp"
#include "T3.hpp"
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
constexpr int n = 200000, trials = 9;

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
    void suffix_min() { l.clear(); dl = 0; }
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
    if constexpr (Mode == 4) {
        for (T x : a) f.add_x_minus_a(x);
        for (size_t i = 0; i < a.size(); ++i) {
            f.add_a_minus_x(1000001);
            f.suffix_min();
            out[i] = f.min_value();
        }
    } else for (size_t i = 0; i < a.size(); ++i) {
        if constexpr (Mode == 1) f.shift(-5, 5);
        if constexpr (Mode == 2) f.prefix_min();
        if constexpr (Mode == 6) f.shift(-5000, 5000);
        if constexpr (Mode == 8) f.add_abs((i&1)?T(n-i):T(i)-n);
        else if constexpr (Mode == 7) f.add_x_minus_a(a[i]);
        else if constexpr (Mode == 5 && true) {
            if ((i&7)==3) f.add_a_minus_x(a[i]);
            else if ((i&7)==5) f.add_x_minus_a(a[i]);
            else f.add_abs(a[i]);
        } else if constexpr (Mode == 3) {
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
    constexpr int K=5;
    vector<T> ans[K];
    for(auto& v:ans) v.resize(n);
    vector<double> ms[K];
    for(int t=0;t<=trials;++t) {
        for(int j=0;j<K;++j) {
            int k=(j+t)%K;
            double dt=0;
            switch(k){
                case 0: dt=run<Mode,SlopeTrick<>>(a,ans[k]);break;
                case 1: dt=run<Mode,SlopeT0<>>(a,ans[k]);break;
                case 2: dt=run<Mode,SlopeT1<>>(a,ans[k]);break;
                case 3: dt=run<Mode,SlopeT2<>>(a,ans[k]);break;
                case 4: dt=run<Mode,SlopeT3<>>(a,ans[k]);break;
            }
            if(t) ms[k].push_back(dt);
        }
        for(int j=1;j<K;++j) if(ans[0]!=ans[j])abort();
    }
    cout << "TIME " << name;
    for (auto& v : ms) {
        sort(v.begin(), v.end());
        cout << ',' << v[trials / 2];
    }
    cout << '\n';
}


template<int Mode, class F>
double more(const vector<T>& a,vector<T>& out) {
    F f,g;
    f.reserve(a.size());g.reserve(a.size());
    if constexpr (Mode<=2) {
        for(int i=0;i<n;++i) (i%2?f:g).add_abs(a[i]);
        if constexpr (Mode==0){ f.shift(-300000,300000); g.shift(-7000,7000); }
        if constexpr (Mode==1) g.shift(900000);
    } else if constexpr(Mode<=4){
        for(int i=0;i<n;++i) f.add_x_minus_a(i);
    } else {
        for(int i=0;i<n;++i) f.add_abs(a[i]);
    }
    using Clock=chrono::steady_clock;
    auto t=Clock::now();
    if constexpr(Mode<=2){
        if constexpr(Mode==2)f.merge(f); else f.merge(g);
    } else if constexpr (Mode==7) {
        for(int i=0;i<n;++i) {
            f.add_a_minus_x(1500000);
            f.suffix_min();
            out[i]=f.min_value();
        }
    } else for(int i=0;i<64;++i){
        T x=Mode==3?i:Mode==4?n-1-i:Mode==5?*f.argmin().second+1+i:900000+i;
        out[i]=f.eval(x);
    }
    auto elapsed=chrono::duration<double,milli>(Clock::now()-t).count();
    if constexpr(Mode<=2){
        out[0]=f.min_value();
        out[1]=f.argmin().first.value();
        out[2]=f.argmin().second.value();
        for(int j=0;j<9;++j)out[j+3]=f.eval(a[j]);
    }
    return elapsed;
}
template<int Mode>
void special(const char* name,const vector<T>& a){
    constexpr int K=5;
    vector<double> ms[K];
    vector<T> ans[K];
    for(auto& z:ans)z.resize(n);
    for(int i=0;i<=9;++i) {
        for(int j=0;j<K;++j){
            int k=(j+i)%K; double dt=0;
            switch(k){
                case 0: dt=more<Mode,SlopeTrick<>>(a,ans[k]);break;
                case 1: dt=more<Mode,SlopeT0<>>(a,ans[k]);break;
                case 2: dt=more<Mode,SlopeT1<>>(a,ans[k]);break;
                case 3: dt=more<Mode,SlopeT2<>>(a,ans[k]);break;
                case 4: dt=more<Mode,SlopeT3<>>(a,ans[k]);break;
            }
            if(i)ms[k].push_back(dt);
        }
        for(int j=1;j<K;++j)if(ans[j]!=ans[0])abort();
    }
    cout<<"TIME "<<name;
    for(auto& v:ms){sort(v.begin(),v.end());cout<<','<<v[4];} cout<<'\n';
}
int main() {
    mt19937 rng(73027);
    vector<T> a(n);
    for (auto& x : a) x = T(rng() % 2000001) - 1000000;
    cout << "TIME case,Trick,T0,T1,T2,T3\n" << fixed << setprecision(3);
    bench<0>("abs", a);
    bench<1>("shift_abs", a);
    bench<2>("prefix_abs", a);
    bench<3>("shift_hinge", a);
    bench<5>("mixed", a);
    bench<6>("wide_shift", a);
    bench<7>("right", a);
    bench<8>("nested", a);
    special<0>("overlap",a);
    special<1>("separate",a);
    special<2>("self",a);
    special<3>("ordered_close",a);
    special<4>("ordered_far",a);
    special<5>("heap_close",a);
    special<6>("heap_far",a);
    special<7>("extract",a);
    sort(a.begin(), a.end());
    bench<0>("ascending", a);
    bench<4>("ordered_hinges", a);
    for (auto& x : a) x = rng() % 16;
    bench<0>("duplicates", a);
}
