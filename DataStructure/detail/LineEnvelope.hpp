#ifndef LineEnvelope_detail_HPP
#define LineEnvelope_detail_HPP

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace line_envelope_detail {

// 64 ビット符号付き整数同士の ax + b は符号付き 128 ビットに収まる。
template<class T, bool Minimize>
struct Traits {
    static_assert(std::is_integral_v<T> && std::is_signed_v<T> && sizeof(T) <= 8,
                  "use signed integers of at most 64 bits");
    using Wide = __int128_t;
    using Answer = std::pair<Wide, int>;
    struct Line {
        T a, b;
        int id;
        Wide value(T x) const { return Wide(a) * x + b; }
        Answer eval(T x) const { return {value(x), id}; }
    };
    static bool better(const Line& p, const Line& q, T x) {
        const Wide y = p.value(x), z = q.value(x);
        if (y == z) return p.id < q.id;
        if constexpr (Minimize) return y < z;
        else return y > z;
    }
    static int issue_id(int& count, int id) {
        if (count == std::numeric_limits<int>::max())
            throw std::length_error("too many lines");
        if (id == -1) id = count;
        ++count;
        return id;
    }
};

} // namespace line_envelope_detail

#endif // LineEnvelope_detail_HPP
