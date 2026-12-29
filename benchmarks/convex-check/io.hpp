#include <immintrin.h>
#include <charconv>
#include <cstring>
#include <string_view>
#include <cstdio>
#include <sys/stat.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cstdlib>
class FastIO {
    const char* input=nullptr;
    int pos=0,end=0;
    int next(){
        if(!input) { int v; if(std::scanf("%d",&v)!=1)std::abort(); return v;}
        while(pos<end && input[pos]<=' ') ++pos;
        int x=0;
        while(pos<end && input[pos]>='0') x=x*10+input[pos++]-'0';
        if(pos<end)++pos;
        return x;
    }
#ifdef __AVX2__
    static __m256i four_digit_groups(__m256i x) {
        // (10, 1)、(100, 1) をリトルエンディアンで詰めた値。
        const auto pairs = _mm256_maddubs_epi16(x, _mm256_set1_epi16(0x010a));
        return _mm256_madd_epi16(pairs, _mm256_set1_epi32(0x10064));
    }
    static __m256i decimal_groups(__m256i a, __m256i b) {
        const auto a4 = four_digit_groups(a), b4 = four_digit_groups(b);
        return _mm256_madd_epi16(_mm256_packs_epi32(a4, b4), _mm256_set1_epi32(0x12710));
    }
    void read_eight(unsigned*& p, std::size_t& left) {
        using V = __m256i;
        const auto zero = _mm256_set1_epi8('0');
        const auto lo = _mm256_setr_epi8(
            0,1,2,3,4,5,6,7,-1,-1,-1,-1,-1,-1,-1,-1, 2,3,4,5,6,7,8,9,-1,-1,-1,-1,-1,-1,-1,-1);
        const auto hi = _mm256_setr_epi8(
            -1,-1,-1,-1,-1,-1,-1,-1,5,6,7,8,9,10,11,12, -1,-1,-1,-1,-1,-1,-1,-1,7,8,9,10,11,12,13,14);
        while (left >= 8 && end - pos >= 72) {
            const char* q = input + pos;
            V a = _mm256_sub_epi8(_mm256_loadu_si256((const V*)q), zero);
            V b = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 4)), zero);
            V c = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 36)), zero);
            V d = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 40)), zero);

            const auto z0=_mm256_setr_epi8(0,0,0,0,0,0,0,0,-1,0,0,0,0,0,0,0,0,-1,0,0,0,0,0,0,0,0,-1,0,0,0,0,0),z1=_mm256_setr_epi8(0,0,0,0,-1,0,0,0,0,0,0,0,0,-1,0,0,0,0,0,0,0,0,-1,0,0,0,0,0,0,0,0,-1);
            auto ab=_mm256_or_si256(_mm256_xor_si256(a,z0),_mm256_xor_si256(b,z1));
            auto cd=_mm256_or_si256(_mm256_xor_si256(c,z0),_mm256_xor_si256(d,z1));
            if(_mm256_movemask_epi8(_mm256_or_si256(ab,cd))) break;

            V x = _mm256_or_si256(_mm256_shuffle_epi8(a, lo), _mm256_shuffle_epi8(b, hi));
            V y = _mm256_or_si256(_mm256_shuffle_epi8(c, lo), _mm256_shuffle_epi8(d, hi));
            V z = decimal_groups(x, y);
            _mm256_storeu_si256((V*)p, _mm256_permute4x64_epi64(z, 0xd8));
            p += 8;
            left -= 8;
            pos += 72;
        }
    }
    void read_nine(unsigned*& p, std::size_t& left) {
        using V = __m256i;
        const auto zero = _mm256_set1_epi8('0');
        const auto lo = _mm256_setr_epi8(
            1,2,3,4,5,6,7,8,-1,-1,-1,-1,-1,-1,-1,-1, 5,6,7,8,9,10,11,12,-1,-1,-1,-1,-1,-1,-1,-1);
        const auto hi = _mm256_setr_epi8(
            -1,-1,-1,-1,-1,-1,-1,-1,3,4,5,6,7,8,9,10, -1,-1,-1,-1,-1,-1,-1,-1,7,8,9,10,11,12,13,14);
        const auto head = _mm256_setr_epi8(
            0,-1,-1,-1,10,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1, 4,-1,-1,-1,14,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1);
        while (left >= 8 && end - pos >= 80) {
            const char* q = input + pos;
            V a = _mm256_sub_epi8(_mm256_loadu_si256((const V*)q), zero);
            V b = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 8)), zero);
            V c = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 40)), zero);
            V d = _mm256_sub_epi8(_mm256_loadu_si256((const V*)(q + 48)), zero);
            // 4 個ごとの区切りは 9, 19, 29, 39 番目。一致しない組は消費しない。
            const auto z0=_mm256_setr_epi8(0,0,0,0,0,0,0,0,0,-1,0,0,0,0,0,0,0,0,0,-1,0,0,0,0,0,0,0,0,0,-1,0,0),z1=_mm256_setr_epi8(0,-1,0,0,0,0,0,0,0,0,0,-1,0,0,0,0,0,0,0,0,0,-1,0,0,0,0,0,0,0,0,0,-1);
            auto ab=_mm256_or_si256(_mm256_xor_si256(a,z0),_mm256_xor_si256(b,z1));
            auto cd=_mm256_or_si256(_mm256_xor_si256(c,z0),_mm256_xor_si256(d,z1));
            if(_mm256_movemask_epi8(_mm256_or_si256(ab,cd))) break;
            V h = _mm256_unpacklo_epi64(_mm256_shuffle_epi8(a, head), _mm256_shuffle_epi8(c, head));
            V x = _mm256_or_si256(_mm256_shuffle_epi8(a, lo), _mm256_shuffle_epi8(b, hi));
            V y = _mm256_or_si256(_mm256_shuffle_epi8(c, lo), _mm256_shuffle_epi8(d, hi));
            V low = decimal_groups(x, y);
            V z = _mm256_add_epi32(low, _mm256_mullo_epi32(h, _mm256_set1_epi32(100000000)));
            _mm256_storeu_si256((V*)p, _mm256_permute4x64_epi64(z, 0xd8));
            p += 8;
            left -= 8;
            pos += 80;
        }
    }
    void read7(unsigned*& p,std::size_t& left) {
        using V=__m256i;
        const auto zero=_mm256_set1_epi8('0');
        const auto idx=_mm256_broadcastsi128_si256(_mm_setr_epi8(-1,0,1,2,3,4,5,6,-1,8,9,10,11,12,13,14));
        while(left>=8 && end-pos>=64){
            const char* q=input+pos;
            auto get=[&](const char* s){
                return _mm256_sub_epi8(_mm256_loadu_si256((const V*)s),zero);
            };
            auto a=get(q),b=get(q+32);
            unsigned bad=(_mm256_movemask_epi8(a)^0x80808080u)|(_mm256_movemask_epi8(b)^0x80808080u);
            if(bad&0xffffffffu)break;
            auto z=decimal_groups(_mm256_shuffle_epi8(a,idx),_mm256_shuffle_epi8(b,idx));
            _mm256_storeu_si256((V*)p,_mm256_permute4x64_epi64(z,0xd8));
            p+=8;left-=8;pos+=64;
        }
    }
    void read6(unsigned*& p,std::size_t& left) {
        using V=__m256i;
        const auto zero=_mm256_set1_epi8('0');
        const auto idx=_mm256_broadcastsi128_si256(_mm_setr_epi8(-1,-1,0,1,2,3,4,5,-1,-1,7,8,9,10,11,12));
        while(left>=8 && end-pos>=58){
            const char* q=input+pos;
            auto get=[&](const char* s){
                return _mm256_sub_epi8(_mm256_set_m128i(_mm_loadu_si128((const __m128i*)(s+14)),_mm_loadu_si128((const __m128i*)s)),zero);
            };
            auto a=get(q),b=get(q+28);
            unsigned bad=(_mm256_movemask_epi8(a)^0x20402040u)|(_mm256_movemask_epi8(b)^0x20402040u);
            if(bad&0x3fff3fffu)break;
            auto z=decimal_groups(_mm256_shuffle_epi8(a,idx),_mm256_shuffle_epi8(b,idx));
            _mm256_storeu_si256((V*)p,_mm256_permute4x64_epi64(z,0xd8));
            p+=8;left-=8;pos+=56;
        }
    }
    void read5(unsigned*& p,std::size_t& left) {
        using V=__m256i;
        const auto zero=_mm256_set1_epi8('0');
        const auto idx=_mm256_broadcastsi128_si256(_mm_setr_epi8(-1,-1,-1,0,1,2,3,4,-1,-1,-1,6,7,8,9,10));
        while(left>=8 && end-pos>=52){
            const char* q=input+pos;
            auto get=[&](const char* s){
                return _mm256_sub_epi8(_mm256_set_m128i(_mm_loadu_si128((const __m128i*)(s+12)),_mm_loadu_si128((const __m128i*)s)),zero);
            };
            auto a=get(q),b=get(q+24);
            unsigned bad=(_mm256_movemask_epi8(a)^0x8200820u)|(_mm256_movemask_epi8(b)^0x8200820u);
            if(bad&0xfff0fffu)break;
            auto z=decimal_groups(_mm256_shuffle_epi8(a,idx),_mm256_shuffle_epi8(b,idx));
            _mm256_storeu_si256((V*)p,_mm256_permute4x64_epi64(z,0xd8));
            p+=8;left-=8;pos+=48;
        }
    }
    void read4(unsigned*& p,std::size_t& left) {
        using V=__m256i;
        const auto zero=_mm256_set1_epi8('0');
        const auto idx=_mm256_broadcastsi128_si256(_mm_setr_epi8(-1,-1,-1,-1,0,1,2,3,-1,-1,-1,-1,5,6,7,8));
        while(left>=8 && end-pos>=46){
            const char* q=input+pos;
            auto get=[&](const char* s){
                return _mm256_sub_epi8(_mm256_set_m128i(_mm_loadu_si128((const __m128i*)(s+10)),_mm_loadu_si128((const __m128i*)s)),zero);
            };
            auto a=get(q),b=get(q+20);
            unsigned bad=(_mm256_movemask_epi8(a)^0x2100210u)|(_mm256_movemask_epi8(b)^0x2100210u);
            if(bad&0x3ff03ffu)break;
            auto z=decimal_groups(_mm256_shuffle_epi8(a,idx),_mm256_shuffle_epi8(b,idx));
            _mm256_storeu_si256((V*)p,_mm256_permute4x64_epi64(z,0xd8));
            p+=8;left-=8;pos+=40;
        }
    }
#endif
public:
    void try_map_input(){
        struct stat st{};
        if(fstat(0,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>2147483647)return;
        void *p=mmap(nullptr,st.st_size,PROT_READ,MAP_PRIVATE,0,0);
        if(p!=MAP_FAILED) { input=(const char*)p;end=st.st_size; }
    }
    bool read(int& n,int& m){n=next();m=next();return true;}
    void read_n(unsigned* p,std::size_t left) {
        while(left){
#ifdef __AVX2__
            if(left>=8 && pos+80<=end){
                auto was=pos;
                if(input[pos+8]<=' ') read_eight(p,left);
                else if(input[pos+9]<=' ' && input[pos+4]>' ') read_nine(p,left);
                else if(input[pos+7]<=' ') read7(p,left);
                else if(input[pos+6]<=' ') read6(p,left);
                else if(input[pos+5]<=' ') read5(p,left);
                else if(input[pos+4]<=' ') read4(p,left);
                if(was!=pos)continue;
            }
#endif
            *p++=next();
            --left;
        }
    }
    void write_bytes(std::string_view x){
        while(!x.empty()){
            auto w=::write(1,x.data(),x.size());
            if(w<=0)std::abort();
            x.remove_prefix(w);
        }
    }
    void write(unsigned v,char c){
        char w[16];
        auto p=std::to_chars(w,w+14,v).ptr;
        *p++=c;
        write_bytes({w,std::size_t(p-w)});
    }
    void put(char c){write_bytes({&c,1});}
};
