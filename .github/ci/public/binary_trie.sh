for name in BinaryTrie PersistentBinaryTrie; do
    url="${SITE_URL%/}/DataStructure/$name.hpp.html"
    html="$RUNNER_TEMP/$name.html"
    curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
    grep -Fq "/blob/$GITHUB_SHA/DataStructure/$name.hpp" "$html"
    echo "$url"
    if [[ "$name" == BinaryTrie ]]; then
        terms=(min_xor kth_missing min_pair_xor xor_mst_cost)
        problems=(set_xor_min predecessor_problem abc308_g)
    else
        terms=(kth_smallest xor_all count_range)
        problems=(range_kth_smallest)
    fi
    for term in '使用例' 'Verified with' "${terms[@]}"; do
        grep -Fq "$term" "$html"
    done
    for problem in "${problems[@]}"; do
        grep -Fq "tests/verify/binary_trie/$problem.test.cpp" "$html"
    done
done
