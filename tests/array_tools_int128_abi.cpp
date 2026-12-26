#include "../DataStructure/FenwickTree.hpp"
#include "../DataStructure/SparseTable.hpp"
#include <cassert>
#include <vector>

#ifdef ARRAY_TOOLS_INT128_TU1
FenwickTree<__int128> make_ft_i128(int n) {
    std::vector<__int128> a(n, 3);
    a[1024] = __int128(1) << 120;
    return FenwickTree<__int128>(a);
}

FenwickTree<unsigned __int128> make_ft_u128(int n) {
    std::vector<unsigned __int128> a(n, 5);
    a[1024] = static_cast<unsigned __int128>(1) << 127;
    return FenwickTree<unsigned __int128>(a);
}

SparseTable<__int128> make_st_i128() {
    const __int128 big = __int128(1) << 120;
    return SparseTable<__int128>({big, -big, 7, -big + 2});
}

SparseTable<unsigned __int128> make_st_u128() {
    const unsigned __int128 big = static_cast<unsigned __int128>(1) << 127;
    return SparseTable<unsigned __int128>({big, 11, 29, 4});
}
#else
FenwickTree<__int128> make_ft_i128(int n);
FenwickTree<unsigned __int128> make_ft_u128(int n);
SparseTable<__int128> make_st_i128();
SparseTable<unsigned __int128> make_st_u128();

int main() {
    const __int128 big = __int128(1) << 120;
    const unsigned __int128 ubig = static_cast<unsigned __int128>(1) << 127;

    auto ft = make_ft_i128(2050);
    assert(ft.get(1024) == big);
    assert(ft.sum(1023, 1026) == big + 6);
    ft.add(1024, 10);
    assert(ft.get(1024) == big + 10);
    assert(ft.to_vector()[1024] == big + 10);

    auto uft = make_ft_u128(2050);
    assert(uft.get(1024) == ubig);
    assert(uft.sum(1024, 1026) == ubig + 5);
    assert(uft.to_vector()[1024] == ubig);

    auto st = make_st_i128();
    auto st_copy = st;
    assert(st.get(0) == big && st.prod(0, 2) == -big && st.prod(2, 4) == -big + 2);
    st.build({9, 4});
    assert(st.all_prod() == 4 && st_copy.prod(0, 2) == -big);

    auto ust = make_st_u128();
    assert(ust.get(0) == ubig && ust.prod(0, 2) == 11 && ust.all_prod() == 4);
    return 0;
}
#endif
