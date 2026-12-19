#include "../Algorithm/combinatorial_enumeration.hpp"

bool check_enumeration_other_tu() {
    auto a = first_combination(5, 2);
    auto b = first_pairing(4);
    return next_combination(a, 5) && next_pairing(b) && a[1] == 2 && b[1] == 2;
}
