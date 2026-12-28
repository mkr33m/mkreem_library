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
    template<int D, class Mint>
    __attribute__((target("avx2")))
    void split(Mint* dst, int n, const Mint* inv, unsigned* state) const {
        for (int i=0; i<n; i+=16) {
            Mint tmp[16];
            apply<true>(tmp, dst+i, inv+i, D);
            apply<false>(dst+i, tmp, inv+i, 16);
        }
    }

};
struct Print : io::Output {
    // 7〜9 桁なら上位の 1〜3 桁と、下位の 3 桁ずつを分けて書く。
    template<class Mint>
    void space(const std::vector<Mint>& a) {
        char triple[4004];
        for (int j = 0; j < 1000; ++j) {
            triple[4 * j] = char('0' + j / 100);
            triple[4 * j + 1] = char('0' + j / 10 % 10);
            triple[4 * j + 2] = char('0' + j % 10);
            triple[4 * j + 3] = ' ';
        }
        const int n = int(a.size());
        for (int i = 0; i < n;) {
            const int end = i + std::min(1024, n - i);
            if (pos + 11 * (end - i) > int(sizeof(buf))) flush();
            for (; i < end; ++i) {
                const unsigned x = a[i].val();
                if (x < 1000000) {
                    if (x == 0) {
                        std::memcpy(buf + pos, "0 ", 2);
                        pos += 2;
                    } else write(x, ' ');
                    continue;
                }
                const unsigned h = x / 1000000, skip = (h < 100) + (h < 10);
                char* p = buf + pos;
                std::memcpy(p, triple + 4 * h + skip, 4);
                p += 3 - skip;
                std::memcpy(p, triple + 4 * (x / 1000 % 1000), 4);
                std::memcpy(p + 3, triple + 4 * (x % 1000), 4);
                pos += 10 - skip;
            }
        }
        if (n) buf[pos - 1] = '\n';
    }
    template<class Mint>
    void quad(const std::vector<Mint>& a) {
        const int n = int(a.size());
        for (int i = 0; i < n;) {
            const int end = i + std::min(1024, n - i);
            if (pos + 11 * (end - i) > int(sizeof(buf))) flush();
            for (; i < end; ++i) {
                const unsigned x = a[i].val();
                if (x < 10000000) {
                    if (x == 0) {
                        std::memcpy(buf + pos, "0 ", 2);
                        pos += 2;
                    } else write(x, ' ');
                    continue;
                }
                const unsigned h = x / 100000000;
                char* p = buf + pos;
                *p = char('0' + h);
                p += h != 0;
                std::memcpy(p, digits + 4 * (x / 10000 % 10000), 4);
                std::memcpy(p + 4, digits + 4 * (x % 10000), 4);
                p[8]=' ';
                pos += 9 + (h!=0);
            }
        }
        if (n) buf[pos - 1] = '\n';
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
        Trial direct;
        direct.prepare(b);
        t.prepare(b);
        t.compose<M>(d);
        Array g(n);
        g[0]=1;
        int len = (n-1)/16*16;
        std::vector<int> order={0,1,2,3,4,5,6,7,8,9,10};
        Bench table[11];
        const char* names[]={"total","inverse","blocks","register","memory","delayedReg","delayedMem","constD","output","triple","quad"};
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
                        std::iota(a.begin(),a.end(),M(i+1));
                        auto tmp=batch_inv(a);
                        asm volatile(""::"r"(tmp.data()):"memory");
                    }
                }
                if(v==2 || v==7) {
                    int end = v==2?len+1:17;
                    for(int i=1;i<end;i+=16){
                        M tmp[16];
                        direct.apply<true>(tmp, g.data()+i, inv.data()+i-1,std::min(d,i));
                        direct.apply<false>(g.data()+i, tmp, inv.data()+i-1,16);
                    }
                    if(v==7) {
                        if(d==10) direct.split<10>(g.data()+17,len-16,inv.data()+16,state);
                        if(d==16) direct.split<16>(g.data()+17,len-16,inv.data()+16,state);
                        if(d==4) direct.split<4>(g.data()+17,len-16,inv.data()+16,state);
                    }
                }
                if(v==3) t.chain<false,false>(g.data()+1,len,inv.data(),state);
                if(v==4) t.chain<true,false>(g.data()+1,len,inv.data(),state);
                if(v==5) t.chain<false,true>(g.data()+1,len,inv.data(),state);
                if(v==6) t.chain<true,true>(g.data()+1,len,inv.data(),state);
                if(v==8) printer.write_many(want,' ');
                if(v==9) printer.space(want);
                if(v==10) printer.quad(want);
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
        for(int v=0;v<=10;++v)std::fprintf(stderr," %s=%.3f",names[v],table[v].median());
        std::fprintf(stderr,"\n");
    }
}
