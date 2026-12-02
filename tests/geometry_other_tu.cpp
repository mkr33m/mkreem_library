#include "../Geometry/geometry_integer.hpp"
#include "../Geometry/geometry.hpp"

int check_geometry_other_translation_unit() {
    return geom::ccw({0, 0}, {2, 0}, {1, 0});
}
