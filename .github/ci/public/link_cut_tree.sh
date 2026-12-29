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
grep -Fq 'edge_side_prod' "$html"
grep -Fq 'path_prod' "$html"
for name in OfflineDynamicTreePath OfflineDynamicForestSum; do
    url="${SITE_URL%/}/DataStructure/$name.hpp.html"
    html="$RUNNER_TEMP/$name-page.html"
    curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
    echo "$url"
    grep -Fq "/blob/$GITHUB_SHA/DataStructure/$name.hpp" "$html"
    grep -Fq '使用例' "$html"
    if [[ "$name" == OfflineDynamicTreePath ]]; then
        grep -Fq 'query_prod' "$html"
        grep -Fq '/DataStructure/LinkCutTree.hpp.html' "$html"
        tasks="vertex_add_path_sum vertex_set_path_composite"
    else
        grep -Fq 'query_subtree_sum' "$html"
        tasks="vertex_add_subtree_sum"
    fi
    for task in $tasks; do
        grep -Fq "tests/verify/offline_dynamic_tree/dynamic_tree_$task.test.cpp" "$html"
    done
done
