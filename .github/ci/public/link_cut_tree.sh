url="${SITE_URL%/}/DataStructure/LinkCutTree.hpp.html"
html="$RUNNER_TEMP/LinkCutTree-page.html"
curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
grep -Fq "/blob/$GITHUB_SHA/DataStructure/LinkCutTree.hpp" "$html"
grep -Fq '使用例' "$html"
grep -Fq '部分木' "$html"
grep -Fq 'LinkCutTreeSum' "$html"
for task in vertex_add_path_sum vertex_set_path_composite vertex_add_subtree_sum; do
    grep -Fq "tests/verify/link_cut_tree/dynamic_tree_$task.test.cpp" "$html"
done
echo "$url"
for target in Graph/HeavyLightLazy Graph/EulerTour_AbelianGroup Others/Monoid; do
    grep -Fq "/$target.hpp.html" "$html"
done
