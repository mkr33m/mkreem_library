# 本文と、対応する Verify へのリンクを全ページで確認する。
root="${EULER_HTML_ROOT:-_site/Graph}"
for pair in EulerTour:jump_on_tree EulerTourIndex:jump_on_tree \
            EulerTour_Monoid:vertex_set_path_composite EulerTour_Monoid:vertex_add_subtree_sum \
            EulerTour_Group:vertex_add_path_sum EulerTour_AbelianGroup:abelian_vertex_add_path_sum \
            EulerTour_Lazy:lazy_vertex_add_subtree_sum; do
    page="${pair%:*}.hpp"
    html="$root/$page.html"
    grep -Fq '使用例' "$html"
    grep -Fq 'Verified with' "$html"
    grep -Fq "tests/verify/euler_tour/${pair#*:}.test.cpp" "$html"
    grep -Fq "/blob/$GITHUB_SHA/Graph/$page" "$html"
    echo "$page -> ${pair#*:}"
done
