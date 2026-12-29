#include "DataStructure/SlopeTrick.hpp"
#include <algorithm>
#include <random>
#include <iostream>
#include <set>
#include <cstdlib>
#include <climits>
using namespace std;
struct Model {
    multiset<long long> lo,hi;
    long long m=0,a=0,b=0;
    void hinge(long long x,bool left) {
        if(left) {
            hi.insert(x-b);
            auto it=hi.begin();
            auto y=*it+b; hi.erase(it);
            m+=x-y; lo.insert(y-a);
        } else {
            lo.insert(x-a);
            auto it=prev(lo.end());
            auto y=*it+a;lo.erase(it);
            m+=y-x;hi.insert(y-b);
        }
    }
    long long eval(long long x)const{
        long long y=m;
        for(auto q:lo) y+=max(0LL,q+a-x);
        for(auto q:hi) y+=max(0LL,x-b-q);
        return y;
    }
    void join(Model& o){
        m+=o.m;
        for(auto q:o.lo) hinge(q+o.a,true);
        for(auto q:o.hi) hinge(q+o.b,false);
        o=Model{};
    }
};
mt19937 rng(9120001);
long long tested=0;
template<typename T> void validate(const T& f,const Model& q){
    ++tested;
    if(f.size()!=q.lo.size()+q.hi.size()||f.min_value()!=q.m)abort();
    auto [l,r]=f.argmin();
    if(bool(l)!=!q.lo.empty()||bool(r)!=!q.hi.empty())abort();
    if(l&&*l!=*q.lo.rbegin()+q.a)abort();
    if(r&&*r!=*q.hi.begin()+q.b)abort();
    if(tested%11==0){
        long long x=int(rng()%8001)-4000;
        if(f.eval(x)!=q.eval(x))abort();
    }
}
template<class T> void test(){
    for(int round=0;round<160;++round) {
        Model q[2];
        T f[2];
        for(int step=0;step<1800;++step) {
            int i=rng()%2,j=i^1;
            long long x=int(rng()%4001)-2000;
            if(round%3==0)x=step/3;
            if(round%3==1)x=int(rng()%15)-7;
            auto& a=f[i];auto& b=q[i];
            int k=rng()%100;
            if(step<610) k=round%4==1?76:round%4==2?88:k%67;
            if(k<58){a.add_abs(x);b.hinge(x,true);b.hinge(x,false);}
            else if(k<67){
                long long l=int(rng()%10)-5,r=l+rng()%13;
                a.shift(l,r);b.a+=l;b.b+=r;
            }else if(k<78){a.add_a_minus_x(x);b.hinge(x,true);}
            else if(k<90){a.add_x_minus_a(x);b.hinge(x,false);}
            else if(k<93){a.add_all(x);b.m+=x;}
            else if(k<96){a.merge(f[j]);b.join(q[j]);validate(f[j],q[j]);}
            else if(k==96){a.prefix_min();b.hi.clear();}
            else if(k==97){a.suffix_min();b.lo.clear();}
            else if(k==98&&a.size()<500){
                Model c=b;
                a.merge(a);b.join(c);
            }else if(k==99&&step%73==0){a.clear();b=Model{};}
            validate(a,b);
        }
    }
}
int main(){test<SlopeTrick<int,long long>>();test<SlopeTrick<long long,__int128>>();cout<<"TEST multiset "<<tested<<endl;}
