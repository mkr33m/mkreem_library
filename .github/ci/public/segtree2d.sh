# Check the live pages, examples, revision and links to the relevant tests.
check_live_segtree2d() {
    local page="$1" method="$2" problem="$3"
    local url="${SITE_URL%/}/DataStructure/$page.hpp.html"
    local html="$RUNNER_TEMP/$page.html"
    curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
    grep -Fq "/blob/$GITHUB_SHA/DataStructure/$page.hpp" "$html"
    grep -Fq '使用例' "$html"
    grep -Fq "$method" "$html"
    grep -Fq "tests/verify/segtree2d/$problem.test.cpp" "$html"
    echo "$url"
}
check_live_segtree2d Segtree2D max_bottom abc228_f
check_live_segtree2d CompressedSegtree2D min_left_x rectangle_sum
check_live_segtree2d DynamicSegtree2D all_prod point_add_rectangle_sum
check_live_segtree2d DualSegtree2D materialize typical90_ab
check_live_segtree2d RectangleAddSum2D prefix tessoku_book_h
