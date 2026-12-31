#include "../Geometry/geometry_integer.hpp"
#include "../Geometry/geometry.hpp"

#include <cassert>
#include <type_traits>

int check_geometry_other_translation_unit() {
    // using namespace geom なしで、通常の数値リテラルを使える。
    geom::Point p(2, 4), q(4, -2);
    geom::Point o = (p + q) / 2.0;
    static_assert(std::is_same_v<decltype((p + q) / 2.0), geom::Point>);
    static_assert(std::is_same_v<decltype(2 * p), geom::Point>);
    static_assert(std::is_same_v<decltype(std::complex<double>{} / 2.0), std::complex<double>>);
    assert(o == geom::Point(3, 1) && (p + q) / 2 == o);
    assert(p / 4 == geom::Point(0.5L, 1) && q / 2.0f == geom::Point(2, -1));
    assert(o * 2 == p + q && 2 * o == p + q);
    assert(o * 2.0 == p + q && 2.0 * o == p + q);
    assert((p + q) / 2.0L == o && 2.0L * o == o * 2.0L);
    assert(p * q == geom::Point(16, 12) && p / q == geom::Point(0, 1));
    return geom::ccw({0, 0}, {2, 0}, {1, 0});
}
