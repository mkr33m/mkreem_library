#include "Math/SparseFPSExp.hpp"
#include "tests/verify/modint/yosupo_io.hpp"
#include <chrono>
#include <random>
#include <cstdio>
#include <cstdlib>
using M = ModInt998244353;
using Terms = std::vector<std::pair<int,M>>;
using Array = std::vector<M>;
using Clock = std::chrono::steady_clock;
struct Trial : sparse_fps_detail::Block16 {
    // G = F K とおく。前の区間の K に F を掛ける操作と、そこから
    // 次の区間の QH を作る操作を合成し、出力 G が確定するのを待たずに進む。
    template<class Mint>
    __attribute__((target("avx2")))
    void compose(int d) {
        Mint c[16][16]{}, f[16];
        const Mint r_inv = Mint(1ULL << 32).inv();
        for (int j = 0; j < 2; ++j) {
            op.store(f + j * 8, right[0].lo[j]);
            for (int h = 0; h < d; ++h) op.store(c[h] + j * 8, left[h].lo[j]);
        }
        for (auto& x : f) x *= r_inv;
        for (int h = 0; h < 16; ++h) {
            Mint a[16]{};
            for (int k = 0; k < d && k <= h; ++k)
                for (int j = 0; j < 16; ++j) a[j] += f[h - k] * c[k][j];
            pack(left[15 - h], a);
        }
    }

    struct Pair { V v[2]; };

    __attribute__((target("avx2"), always_inline))
    inline V norm(V z) const {
        return _mm256_min_epu32(z, _mm256_sub_epi32(z, op.m));
    }

    template<bool Output, bool Memory>
    __attribute__((target("avx2"), always_inline))
    inline Pair product(Pair a, const void* inv, const unsigned* src) const {
        V x[2]{}, y[2]{};
        const Column* mat = Output ? right : left;
        #pragma GCC unroll 16
        for (int h = 0; h < 16; ++h) {
            V w = Memory ? _mm256_set1_epi32(src[h])
                         : _mm256_permutevar8x32_epi32(a.v[h / 8], _mm256_set1_epi32(h % 8));
            for (int j = 0; j < 2; ++j) {
                if (Output && h >= 8 * (j + 1)) continue;
                x[j] = _mm256_add_epi64(x[j], _mm256_mul_epu32(mat[h].lo[j], w));
                y[j] = _mm256_add_epi64(y[j], _mm256_mul_epu32(mat[h].hi[j], w));
            }
        }
        Pair b;
        for (int j = 0; j < 2; ++j) {
            V z = _mm256_blend_epi32(_mm256_srli_epi64(reduce(x[j]), 32), reduce(y[j]), 0xaa);
            if constexpr (!Output) z = op.mul(z, Mul::load(static_cast<const char*>(inv) + 32 * j));
            else z = _mm256_min_epu32(z, _mm256_sub_epi32(z, _mm256_add_epi32(op.m, op.m)));
            b.v[j] = norm(z);
        }
        return b;
    }

    template<bool Memory, bool Delay, class Mint>
    __attribute__((target("avx2")))
    void chain(Mint* dst, int n, const Mint* inv, unsigned* state) const {
        Pair a{{Mul::load(state), Mul::load(state + 8)}};
        for (int i = 0; i < n; i += 16) {
            a = product<false, Memory>(a, inv + i, state);
            if constexpr (Memory) __builtin_memcpy(state, &a, 64);
            Pair b = Delay ? a : product<true, Memory>(a, nullptr, state);
            __builtin_memcpy(dst + i, &b, 64);
        }
        if constexpr (!Memory) __builtin_memcpy(state, &a, 64);
        if constexpr (Delay) {
            for (int i = 0; i < n; i += 16) {
                unsigned t[16];
                __builtin_memcpy(t, dst + i, 64);
                Pair b = product<true, true>({}, nullptr, t);
                __builtin_memcpy(dst + i, &b, 64);
            }
        }
    }
    // s = hi*R + lo。先に v = inv/R (mod m) を求め、(hi*inv + lo*v)/R を計算する。
    // v <= m、hi, lo < R より中間値は 2mR 未満、Montgomery 剰余後は 3m 未満。
    __attribute__((target("avx2"), always_inline))
    inline V divide(V s, V inv) const {
        V v = _mm256_mul_epu32(_mm256_mul_epu32(inv, op.neg_inv), op.m);
        // inv は下位 32 bit だけ使う。0 < inv < m より補正で必ず繰り上がる。
        v = _mm256_add_epi64(_mm256_srli_epi64(v, 32), _mm256_set1_epi64x(1));
        V z = _mm256_add_epi64(_mm256_mul_epu32(_mm256_srli_epi64(s, 32), inv),
                                _mm256_mul_epu32(s, v));
        return _mm256_add_epi64(z, _mm256_mul_epu32(_mm256_mul_epu32(z, op.neg_inv), op.m));
    }
    __attribute__((target("avx2"), always_inline))
    inline V short_reduce(V s) const {
        return _mm256_add_epi64(s, _mm256_mul_epu32(_mm256_mul_epu32(s, op.neg_inv), op.m));
    }
    template<bool Output, bool Fast, class Mint>
    __attribute__((target("avx2"), always_inline))
    inline void transform(Mint* dst, const Mint* src, const Mint* inv, int d) const {
        V x[2]{}, y[2]{};
        const Column* mat = Output ? right : left;
        #pragma GCC unroll 16
        for (int h = 0; h < (Output ? 16 : d); ++h) {
            V w = _mm256_set1_epi32(src[Output ? h : -1-h].val());
            for (int j = 0; j < 2; ++j) {
                if (!Output || h < 8 * j + 4) x[j] = _mm256_add_epi64(x[j], _mm256_mul_epu32(mat[h].lo[j], w));
                if (!Output || h < 8 * j + 8) y[j] = _mm256_add_epi64(y[j], _mm256_mul_epu32(mat[h].hi[j], w));
            }
        }
        for (int j = 0; j < 2; ++j) {
            V l,r;
            if constexpr (!Output && Fast) {
                V v = Mul::load(inv + 8*j);
                l = divide(x[j], v);
                r = divide(y[j], _mm256_srli_epi64(v,32));
            } else {
                l = Output ? short_reduce(x[j]) : reduce(x[j]);
                r = Output && !j ? short_reduce(y[j]) : reduce(y[j]);
            }
            V z = _mm256_blend_epi32(_mm256_srli_epi64(l,32),r,0xaa);
            if constexpr (!Output && !Fast) z = op.mul(z, Mul::load(inv+8*j));
            else z = _mm256_min_epu32(z, _mm256_sub_epi32(z, _mm256_add_epi32(op.m, op.m)));
            if constexpr(Output)
                z = _mm256_permutevar8x32_epi32(z, _mm256_setr_epi32(0,2,4,6,1,3,5,7));
            op.store(dst+8*j,z);
        }
    }
    template<bool Fast, int D, class Mint>
    __attribute__((target("avx2")))
    void cube(Mint* dst, int n, const Mint* inv, int d) const {
        for(int i=0;i<n;i+=16) {
            Mint tmp[16];
            transform<false,Fast>(tmp,dst+i,inv+i,i==0?1:(D?D:d));
            transform<true,Fast>(dst+i,tmp,inv+i,16);
        }
    }
    __attribute__((target("avx2")))
    void rearrange() {
        for(int h=0;h<16;++h) {
            M a[16],b[16];
            for(int j=0;j<2;++j) op.store(a+8*j,right[h].lo[j]);
            for(int j=0;j<16;++j) b[(j&8) + 2*(j&3) + ((j&4)>>2)] = a[j];
            pack(right[h],b);
        }
    }
    template<bool Fast, bool Four, bool Delay, class Mint>
    __attribute__((target("avx2")))
    void next(Mint* dst, int n, const Mint* inv) const {
        alignas(32) Mint state[16]{};
        state[15]=1;
        for(int i=0;i<n;i+=16) {
            transform<false,Fast>(state,state+16,inv+i,16);
            if constexpr (Delay) __builtin_memcpy(dst+i, state, 64);
            else if constexpr (Four) transform<true,Fast>(dst+i,state,inv+i,16);
            else apply<false>(dst+i,state,inv+i,16);
        }
        if constexpr(Delay) for(int i=0;i<n;i+=16) {
            if constexpr(Four) transform<true,Fast>(dst+i,dst+i,inv+i,16);
            else apply<false>(dst+i,dst+i,inv+i,16);
        }
    }

};
struct Print : io::Output {
    // x < 10^9。4 桁の組を 2 桁ずつに分解して ASCII に変換する。
    __attribute__((target("avx2"), always_inline))
    static inline __m256i eight(__m256i x) {
        auto q = _mm256_srli_epi64(_mm256_mul_epu32(x, _mm256_set1_epi32(3518437209U)), 45);
        auto h = _mm256_srli_epi64(_mm256_mul_epu32(x, _mm256_set1_epi32(1441151881)), 57);
        auto u = _mm256_or_si256(_mm256_slli_epi64(x, 32), q);
        auto v = _mm256_or_si256(_mm256_slli_epi64(q, 32), h);
        auto g = _mm256_sub_epi32(u, _mm256_mullo_epi32(v, _mm256_set1_epi32(10000)));
        auto a = _mm256_srli_epi16(_mm256_mulhi_epu16(g, _mm256_set1_epi16(5243)), 3);
        auto b = _mm256_sub_epi16(g, _mm256_mullo_epi16(a, _mm256_set1_epi16(100)));
        auto c = _mm256_or_si256(a, _mm256_slli_epi32(b, 16));
        auto t = _mm256_mulhi_epu16(c, _mm256_set1_epi16(6554));
        return _mm256_add_epi16(_mm256_set1_epi16(0x3030),
            _mm256_add_epi16(_mm256_slli_epi16(c, 8), _mm256_mullo_epi16(t, _mm256_set1_epi16(-2559))));
    }
    template<int Method,class Mint>
    __attribute__((target("avx2")))
    void format(const std::vector<Mint>& a) {
        char tri[4004]{};
        for(int i=0;i<1000;++i) {
            std::memcpy(tri+4*i,digits+4*i+1,3);
            tri[4*i+3]=' ';
        }
        const int n = int(a.size());
        for (int i = 0; i < n;) {
            const int end = i + std::min(1024, n - i);
            if (pos + 11 * (end - i) > int(sizeof(buf))) flush();
            char* p = buf + pos;
            if constexpr(Method == 2 || Method == 3) {
                for(;i+4<=end;i+=4){
                    unsigned v[4];
                    for(int j=0;j<4;++j) v[j]=a[i+j].val();
                    __m128i s; __builtin_memcpy(&s,v,16);
                    const auto w=eight(_mm256_cvtepu32_epi64(s));
                    unsigned long long packed[4];
                    __builtin_memcpy(packed,&w,32);
                    #pragma GCC unroll 4
                    for(int j=0;j<4;++j) {
                        unsigned x=v[j];
                        const unsigned h=x/100000000;
                        if constexpr(Method==2) {
                            *p=char('0'+h);
                            p+=h!=0;
                            if(x<10000000){
                                pos=int(p-buf);
                                write(x,' ');
                                p=buf+pos;
                            } else {
                                std::memcpy(p,packed+j,8);
                                p[8]=' ';
                                p+=9;
                            }
                        } else {
                            if(x<10000000) {
                                pos=int(p-buf);
                                write(x,' ');
                                p=buf+pos;
                            } else {
                                *p=char('0'+h);
                                p+=h!=0;
                                std::memcpy(p,packed+j,8);
                                p[8]=' ';
                                p+=9;
                            }
                        }
                    }
                }
            }
            for(;i<end;++i){
                const unsigned x=a[i].val();
                if (x < (Method==0?1000000:10000000)) {
                    pos=int(p-buf);
                    write(x, ' ');
                    p=buf+pos;
                    continue;
                }
                if constexpr(Method==0){
                    unsigned h=x/1000000,skip=(h<100)+(h<10);
                    std::memcpy(p,tri+4*h+skip,4);
                    p+=3-skip;
                    std::memcpy(p,tri+4*(x/1000%1000),4);
                    std::memcpy(p+3,tri+4*(x%1000),4);
                    p+=7;
                } else if constexpr(Method==4) {
                    unsigned h=x/100000000;
                    *p=char('0'+h);
                    p+=h!=0;
                    unsigned long long l,r;
                    unsigned q=x/10000;
                    unsigned A,B;
                    std::memcpy(&A,digits+4*(q-h*10000),4);
                    std::memcpy(&B,digits+4*(x-q*10000),4);
                    l=A; r=B;
                    l|=r<<32;
                    std::memcpy(p,&l,8);
                    p[8]=' ';
                    p+=9;
                } else {
                    unsigned h=x/100000000;
                    *p=char('0'+h);
                    p+=h!=0;
                    std::memcpy(p,digits+4*(x/10000%10000),4);
                    std::memcpy(p+4,digits+4*(x%10000),4);
                    p[8]=' ';
                    p+=9;
                }
            }
            pos=int(p-buf);
        }
        if (n) buf[pos-1]='\n';
    }
    template<int Kind, class Mint>
    __attribute__((target("avx2")))
    void fast(const std::vector<Mint>& a) {
        const int n = int(a.size());
        for (int i = 0; i < n;) {
            const int end = i + std::min(1024, n - i);
            if (pos + 11 * (end - i) > int(sizeof(buf))) flush();
            char* p = buf + pos;
            for (; i + 4 <= end; i += 4) {
                __m128i v;
                __builtin_memcpy(&v,a.data()+i,16);
                if (_mm_movemask_epi8(_mm_cmplt_epi32(v,_mm_set1_epi32(10000000)))) {
                    if(_mm_testz_si128(v,v)) {
                        std::memcpy(p,"0 0 0 0 ",8);
                        p+=8;
                    } else {
                        pos=int(p-buf);
                        for(int j=0;j<4;++j) write(a[i+j].val(),' ');
                        p=buf+pos;
                    }
                    continue;
                }
                auto x = _mm256_cvtepu32_epi64(v);
                auto bytes = eight(x);
                auto h = _mm256_srli_epi64(_mm256_mul_epu32(x, _mm256_set1_epi32(1441151881)), 57);
                unsigned long long d[4], hi[4];
                __builtin_memcpy(d,&bytes,32);
                __builtin_memcpy(hi,&h,32);
                #pragma GCC unroll 4
                for(int j=0;j<4;++j) {
                    if constexpr (Kind == 0) {
                        *p=char('0'+hi[j]);
                        p+=hi[j]!=0;
                    } else if constexpr (Kind==1) {
                        *p=char('0'+hi[j]);
                        p+=a[i+j].val()>=100000000;
                    } else if constexpr (Kind==2) {
                        *p=char('0'+a[i+j].val()/100000000);
                        p+=a[i+j].val()>=100000000;
                    } else {
                        *p=char('0'+hi[j]);
                        p+=(hi[j]+15)>>4;
                    }
                    std::memcpy(p,d+j,8);
                    p[8]=' ';
                    p+=9;
                }
            }
            pos=int(p-buf);
            for (;i<end;++i) write(a[i].val(),' ');
        }
        if(n) buf[pos-1]='\n';
    }

};
const int n = 1000000;
constexpr int rep = 11;
struct Bench {
    double a[rep];
    double median() {
        std::sort(a,a+rep);
        return a[rep/2];
    }
};
Trial t;
Print printer;
int main() {
    std::mt19937 gen(9883);
    for (int d : {10, 16, 4}) {
        Terms terms;
        for (int j=1;j<=d;++j) terms.emplace_back(j,gen());
        auto want=sparse_fps_exp(n,terms);
        Terms b=terms;
        for(auto& [j,x]:b) x*=j;
        Array a(n-1);
        std::iota(a.begin(),a.end(),M(1));
        auto inv=batch_inv(a);
        Trial direct{};
        direct.prepare(b);
        t.prepare(b);
        t.compose<M>(d);
        Trial plain=t;
        for(int j=0;j<8;++j) std::swap(plain.left[j],plain.left[15-j]);
        Trial four=plain;
        four.rearrange();
        Trial a3=direct;
        a3.rearrange();
        for(int j=d;j<16;++j) a3.left[j]=Trial::Column{};
        Array g(n);
        g[0]=1;
        int len = (n-1)/16*16;
        std::vector<int> order={0,1,2,3,4,5,6,7,8,9,10,11,12,13};
        Bench table[14];
        const char* names[]={"total","inverse","blocks","directT","divideT","4rowT","4rowDivT","delay","output","top","cmp","scalar","plus","simd"};
        for(int r=0;r<rep;++r) {
            std::shuffle(order.begin(),order.end(),gen);
            for(int v : order) {
                alignas(32) unsigned state[16]={}; state[15]=1;
                Array z;
                if(v>=2 && v<=7) std::fill(g.begin()+1,g.end(),M());
                auto start=Clock::now();
                if(v==0) z=sparse_fps_exp(n,terms);
                if(v==1) {
                    for(int i=0;i<n-1;i+=4096) {
                        a.resize(std::min(n-1-i,4096));
                        for(int j=0;j<int(a.size());++j) a[j]=M::raw(j+i+1);
                        auto tmp=batch_inv(a);
                        asm volatile(""::"r"(tmp.data()):"memory");
                    }
                }
                if(v==2) {
                    int end = v==2?len+1:17;
                    for(int i=1;i<end;i+=16){
                        M tmp[16];
                        direct.apply<true>(tmp, g.data()+i, inv.data()+i-1,std::min(d,i));
                        direct.apply<false>(g.data()+i, tmp, inv.data()+i-1,16);
                    }
                }
                if(v==3) plain.next<false,false,false>(g.data()+1,len,inv.data());
                if(v==4) plain.next<true,false,false>(g.data()+1,len,inv.data());
                if(v==5) four.next<false,true,false>(g.data()+1,len,inv.data());
                if(v==6) four.next<true,true,false>(g.data()+1,len,inv.data());
                if(v==7) four.next<true,true,true>(g.data()+1,len,inv.data());
                if(v==8) printer.write_many(want,' ');
                if(v==9) printer.fast<0>(want);
                if(v==10) printer.fast<1>(want);
                if(v==11) printer.fast<2>(want);
                if(v==12) printer.fast<3>(want);
                if(v==13) printer.format<3>(want);
                if(v>=8) printer.flush();
                auto stop=Clock::now();
                table[v].a[r]=std::chrono::duration<double,std::milli>(stop-start).count();
                if(v==0 && z!=want) std::abort();
                if(v>=2 && v<=7 && !std::equal(g.begin(),g.begin()+len+1,want.begin())) {
                    std::fprintf(stderr,"bad method %d\n",v);
                    std::abort();
                }
            }
        }
        std::fprintf(stderr,"sparse-exp d=%d",d);
        for(int v=0;v<=13;++v)std::fprintf(stderr," %s=%.3f",names[v],table[v].median());
        std::fprintf(stderr,"\n");
    }
}
