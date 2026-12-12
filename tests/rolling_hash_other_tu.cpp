#include "../String/RollingHash.hpp"

HashValue hash_from_another_translation_unit() {
    return RollingHash("abc").value();
}
const void* powers_from_another_translation_unit() {
    return &RollingHashContext<>().powers();
}
