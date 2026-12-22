# Check all five public interfaces and their verification links.
check_segtree2d() {
    local page="$1" method="$2" problem="$3"
    local html="_site/DataStructure/$page.hpp.html"
    grep -Fq '使用例' "$html"
    grep -Fq "$method" "$html"
    grep -Fq "tests/verify/segtree2d/$problem.test.cpp" "$html"
}
check_segtree2d Segtree2D max_bottom abc228_f
check_segtree2d CompressedSegtree2D min_left_x rectangle_sum
check_segtree2d DynamicSegtree2D all_prod point_add_rectangle_sum
check_segtree2d DualSegtree2D materialize typical90_ab
check_segtree2d RectangleAddSum2D prefix tessoku_book_h
