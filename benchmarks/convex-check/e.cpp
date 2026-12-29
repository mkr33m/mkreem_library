#pragma GCC optimize("O3,unroll-loops")
#include "../../DataStructure/SlopeTrick.hpp"
#include "small.hpp"

using U = unsigned;
using F = SlopeTrick<int, long long>;
constexpr int stop = 1000000001;
FastIO io;
constexpr int block = 65536;
alignas(64) U storage[block+32];
constexpr U* buf=storage+16;
alignas(64) char out[block * 11 + 32];

#ifdef __AVX2__
static inline __m256i hi(__m256i x, int b) {
    auto k = _mm256_set1_epi32(b);
    auto u = _mm256_mul_epu32(x, k);
    auto v = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), k);
    return _mm256_blend_epi32(_mm256_shuffle_epi32(u, 0xb1), v, 0xaa);
}

template<bool Fixed>
static inline __m256i pairs(__m256i x) {
    auto t = _mm256_mulhi_epu16(x, _mm256_set1_epi16(6554));
    auto d = _mm256_sub_epi16(_mm256_slli_epi16(x, 8), _mm256_mullo_epi16(t, _mm256_set1_epi16(2559)));
    if constexpr (Fixed) return _mm256_or_si256(d,_mm256_set1_epi8('0'));
    auto z = _mm256_cmpeq_epi8(d, _mm256_setzero_si256());
    auto lead = _mm256_xor_si256(z, _mm256_add_epi64(z, _mm256_set1_epi64x(1)));
    return _mm256_sub_epi8(_mm256_or_si256(d, _mm256_set1_epi8('0')),
                            _mm256_and_si256(lead, _mm256_set1_epi8(16)));
}

template<bool Fixed>
static inline void encode(char* dst, __m256i a) {
    auto q = _mm256_srli_epi32(hi(a,1374389535),5);
    auto h = _mm256_srli_epi32(hi(a,1125899907),18);
    auto v = _mm256_add_epi32(_mm256_slli_epi32(q,16),
                 _mm256_mullo_epi32(h,_mm256_set1_epi32(1 - 65536 * 10000)));
    auto x = _mm256_srli_epi16(_mm256_mulhi_epu16(v,_mm256_set1_epi16(5243)),3);
    auto y = _mm256_sub_epi16(v,_mm256_mullo_epi16(x,_mm256_set1_epi16(100)));
    auto u = pairs<Fixed>(_mm256_unpacklo_epi16(x,y));
    auto w = pairs<Fixed>(_mm256_unpackhi_epi16(x,y));
    auto rem = _mm256_sub_epi32(a,_mm256_mullo_epi32(q,_mm256_set1_epi32(100)));
    auto tens = _mm256_mulhi_epu16(rem,_mm256_set1_epi16(6554));
    auto t = _mm256_add_epi32(_mm256_set1_epi32(0x203030),
            _mm256_sub_epi32(_mm256_slli_epi32(rem,8),_mm256_mullo_epi16(tens,_mm256_set1_epi16(2559))));
    if constexpr(!Fixed) t = _mm256_sub_epi32(t,_mm256_and_si256(_mm256_cmpgt_epi32(_mm256_set1_epi32(10),a),_mm256_set1_epi32(16)));
    auto m = _mm256_alignr_epi8(w,u,13);
    auto join = [&](auto data, __m128i a, __m128i b) {
        return _mm256_or_si256(_mm256_shuffle_epi8(data,_mm256_broadcastsi128_si256(a)),
                               _mm256_shuffle_epi8(t,_mm256_broadcastsi128_si256(b)));
    };
    auto l = join(u, _mm_setr_epi8(0,1,2,3,4,5,6,7,-1,-1,-1,8,9,10,11,12),
                     _mm_setr_epi8(-1,-1,-1,-1,-1,-1,-1,-1,0,1,2,-1,-1,-1,-1,-1));
    auto r = join(m, _mm_setr_epi8(0,1,2,-1,-1,-1,3,4,5,6,7,8,9,10,-1,-1),
                     _mm_setr_epi8(-1,-1,-1,4,5,6,-1,-1,-1,-1,-1,-1,-1,-1,8,9));
    auto e = join(w, _mm_setr_epi8(-1,8,9,10,11,12,13,14,15,-1,-1,-1,-1,-1,-1,-1),
                     _mm_setr_epi8(10,-1,-1,-1,-1,-1,-1,-1,-1,12,13,14,-1,-1,-1,-1));
    _mm_storeu_si128((__m128i*)dst,_mm256_castsi256_si128(l));
    _mm_storeu_si128((__m128i*)(dst+16),_mm256_castsi256_si128(r));
    _mm_storeu_si128((__m128i*)(dst+32),_mm256_castsi256_si128(e));
    _mm_storeu_si128((__m128i*)(dst+44),_mm256_extracti128_si256(l,1));
    _mm_storeu_si128((__m128i*)(dst+60),_mm256_extracti128_si256(r,1));
    _mm_storeu_si128((__m128i*)(dst+76),_mm256_extracti128_si256(e,1));
}
template<bool Fixed>
static inline void put9(char* dst, __m256i a) {
    // q = a / 10, h = a / 10^5。上の 8 桁を 4 桁ずつ、次に 2 桁ずつ分ける。
    auto q = hi(a, 429496730);
    auto h = _mm256_srli_epi32(hi(a, 1407374884), 15);
    auto t = _mm256_sub_epi32(_mm256_add_epi32(a, _mm256_set1_epi32(0x2030)),
                             _mm256_mullo_epi32(q, _mm256_set1_epi32(10)));
    auto v = _mm256_add_epi32(_mm256_slli_epi32(q, 16),
                             _mm256_mullo_epi32(h, _mm256_set1_epi32(1 - 65536 * 10000)));
    auto x = _mm256_srli_epi16(_mm256_mulhi_epu16(v, _mm256_set1_epi16(5243)), 3);
    auto y = _mm256_sub_epi16(v, _mm256_mullo_epi16(x, _mm256_set1_epi16(100)));
    auto u = pairs<Fixed>(_mm256_unpacklo_epi16(x, y));
    auto w = pairs<Fixed>(_mm256_unpackhi_epi16(x, y));
    // 各 128 bit レーンで 4 個分の上位 8 桁と、末尾の 1 桁・空白を合成。
    auto m = _mm256_alignr_epi8(w, u, 14);
    auto l = _mm256_or_si256(
        _mm256_shuffle_epi8(u, _mm256_broadcastsi128_si256(
            _mm_setr_epi8(0,1,2,3,4,5,6,7,-1,-1,8,9,10,11,12,13))),
        _mm256_shuffle_epi8(t, _mm256_broadcastsi128_si256(
            _mm_setr_epi8(-1,-1,-1,-1,-1,-1,-1,-1,0,1,-1,-1,-1,-1,-1,-1))));
    auto r = _mm256_or_si256(
        _mm256_shuffle_epi8(m, _mm256_broadcastsi128_si256(
            _mm_setr_epi8(0,1,-1,-1,2,3,4,5,6,7,8,9,-1,-1,10,11))),
        _mm256_shuffle_epi8(t, _mm256_broadcastsi128_si256(
            _mm_setr_epi8(-1,-1,4,5,-1,-1,-1,-1,-1,-1,-1,-1,8,9,-1,-1))));
    auto e = _mm256_alignr_epi8(_mm256_shuffle_epi32(t, 0xff), w, 10);
    _mm_storeu_si128((__m128i*)dst, _mm256_castsi256_si128(l));
    _mm_storeu_si128((__m128i*)(dst + 16), _mm256_castsi256_si128(r));
    _mm_storel_epi64((__m128i*)(dst + 32), _mm256_castsi256_si128(e));
    _mm_storeu_si128((__m128i*)(dst + 40), _mm256_extracti128_si256(l, 1));
    _mm_storeu_si128((__m128i*)(dst + 56), _mm256_extracti128_si256(r, 1));
    _mm_storel_epi64((__m128i*)(dst + 72), _mm256_extracti128_si256(e, 1));
}

static inline void put8(char* dst, __m256i a) {
    auto h = _mm256_srli_epi32(hi(a,3518437209u),13);
    auto v = _mm256_add_epi32(_mm256_slli_epi32(a,16), _mm256_mullo_epi32(h,_mm256_set1_epi32(1-65536*10000)));
    auto x = _mm256_srli_epi16(_mm256_mulhi_epu16(v,_mm256_set1_epi16(5243)),3);
    auto y = _mm256_sub_epi16(v,_mm256_mullo_epi16(x,_mm256_set1_epi16(100)));
    auto u = _mm256_or_si256(pairs<false>(_mm256_unpacklo_epi16(x,y)), _mm256_set1_epi64x(0x1000000000000000LL));
    auto w = _mm256_or_si256(pairs<false>(_mm256_unpackhi_epi16(x,y)), _mm256_set1_epi64x(0x1000000000000000LL));
    auto mask = _mm256_broadcastsi128_si256(_mm_setr_epi8(0,1,2,3,4,5,6,7,-1,8,9,10,11,12,13,14));
    auto gap = _mm256_setr_epi64x(0,32,0,32);
    auto r = _mm256_or_si256(_mm256_shuffle_epi8(w,mask),gap);
    auto l = _mm256_or_si256(_mm256_shuffle_epi8(u,mask),gap);
    auto endpair = _mm256_broadcastsi128_si256(_mm_setr_epi8(15,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1));
    auto lasts = _mm256_or_si256(_mm256_shuffle_epi8(w,endpair),_mm256_set1_epi32(8192));
    auto mid = _mm256_alignr_epi8(r,_mm256_or_si256(_mm256_shuffle_epi8(u,_mm256_broadcastsi128_si256(_mm_setr_epi8(-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,15,-1))),_mm256_set1_epi64x(0x2000000000000000LL)),14);
    auto last = _mm256_alignr_epi8(lasts,r,14);
    _mm_storeu_si128((__m128i*)dst,_mm256_castsi256_si128(l));
    _mm_storeu_si128((__m128i*)(dst+16),_mm256_castsi256_si128(mid));
    _mm_storeu_si128((__m128i*)(dst+18),_mm256_castsi256_si128(r));
    _mm_storeu_si128((__m128i*)(dst+32),_mm256_castsi256_si128(last));
    _mm_storeu_si128((__m128i*)(dst+36),_mm256_extracti128_si256(l,1));
    _mm_storeu_si128((__m128i*)(dst+52),_mm256_extracti128_si256(mid,1));
    _mm_storeu_si128((__m128i*)(dst+54),_mm256_extracti128_si256(r,1));
    _mm_storeu_si128((__m128i*)(dst+68),_mm256_extracti128_si256(last,1));
}
#endif
static inline void emit(int n) {
    int i=0;
#ifdef __AVX2__
    if(n<2){ if(n)io.write(buf[0],' '); return; }
    U low=buf[0]<=buf[1]?buf[0]:buf[n-1]<=buf[n-2]?buf[n-1]:0;
    if(std::max(buf[0],buf[n-1])<100000000u){
        for(; i+8<=n; i+=8) put8(out+9*i,_mm256_load_si256((const __m256i*)(buf+i)));
        if(i) io.write_bytes({out,9u*i});
    }else if(std::max(buf[0],buf[n-1])<1000000000u){
        if(low>=100000000u) for(; i+8<=n; i+=8) put9<true>(out+10*i,_mm256_load_si256((const __m256i*)(buf+i)));
        else for(; i+8<=n; i+=8) put9<false>(out+10*i,_mm256_load_si256((const __m256i*)(buf+i)));
        if(i) io.write_bytes({out,10u*i});
    }else{
        if(low>=1000000000u) for(; i+8<=n; i+=8) encode<true>(out+11*i,_mm256_load_si256((const __m256i*)(buf+i)));
        else for(; i+8<=n; i+=8) encode<false>(out+11*i,_mm256_load_si256((const __m256i*)(buf+i)));
        if(i) io.write_bytes({out,11u*i});
    }
#endif
    for (;i<n;++i) io.write(buf[i],' ');
}

struct Stream {
    F f;
    int at = 0, used = 0;
    int count[90000];
    U init(int n) {
        f.reserve(std::min(n,24576));
        U start=0, prev=0, d=0;
        int first=1;
        for (int i=0; i<n; i+=block) {
            int k=std::min(n-i,block);
            io.read_n(buf,k);
            if(i==0) prev=start=buf[0];
            else buf[-1]=prev;
            int j=(i==0);
            if (j==k) continue;
            buf[j-2]=buf[j-1]-d;
            auto insert=[&](int posi) {
                const int delta=int(buf[posi])-int(buf[posi-1]);
                if (used) count[used-1]=i+posi-first;
                first=i+posi;
                f.add_x_minus_a(delta);
                ++used;
            };
            if (!used) { insert(j); ++j; }
#ifdef __AVX2__
            auto changed=[&](int posi){
                auto a=_mm256_loadu_si256((const __m256i*)(buf+posi-2));
                auto b=_mm256_loadu_si256((const __m256i*)(buf+posi-1));
                auto c=_mm256_loadu_si256((const __m256i*)(buf+posi));
                auto m=_mm256_cmpgt_epi32(_mm256_sub_epi32(c,b),_mm256_sub_epi32(b,a));
                return U(_mm256_movemask_ps(_mm256_castsi256_ps(m)));
            };
            for(;j+32<=k;j+=32) {
                U bits=changed(j)|(changed(j+8)<<8)|(changed(j+16)<<16)|(changed(j+24)<<24);
                while(bits){insert(j+__builtin_ctz(bits));bits&=bits-1;}
            }
#endif
            for(;j<k;++j) if(buf[j]-buf[j-1]!=buf[j-1]-buf[j-2]) insert(j);
            prev=buf[k-1];
            d=prev-buf[k-2];
        }
        if (used) count[used-1]=n-first;
        return start;
    }
    int next() const { return f.argmin().second.value_or(stop); }
    int take() {
        const auto before=f.min_value();
        f.add_a_minus_x(stop);
        f.suffix_min();
        return int(stop-(f.min_value()-before));
    }
};
Stream a,b;
int main(){
    io.try_map_input();
    int n,m;
    if (!io.read(n,m)) return 1;
    U val=a.init(n);
    val+=b.init(m);
    int l=a.next(),r=b.next(),k=1;
    buf[0]=val;
    while (l<stop || r<stop) {
        int reps=0;
        U d;
        int t=std::min(l,r);
        if (l==t) { reps=a.count[a.at++]; d=a.take(); l=a.next(); }
        if (r==t) { reps+=b.count[b.at++]; d=b.take(); r=b.next(); }
        while(reps){
            int step=std::min(reps,block-k);
#ifdef __AVX2__
            auto delta=_mm256_set1_epi32(d);
            auto x=_mm256_add_epi32(_mm256_set1_epi32(val),_mm256_mullo_epi32(delta,_mm256_setr_epi32(1,2,3,4,5,6,7,8)));
            auto inc=_mm256_slli_epi32(delta,3);
            for(int j=0;j<step;j+=8) {
                _mm256_storeu_si256((__m256i*)(buf+k+j),x);
                x=_mm256_add_epi32(x,inc);
            }
#else
            for(int j=0;j<step;++j) buf[k+j]=val+d*(j+1);
#endif
            val+=d*step;
            k+=step;
            reps-=step;
            if(k==block){emit(k);k=0;}
        }
    }
    emit(k);
    io.put('\n');
}
