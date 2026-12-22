for name in BinaryTrie PersistentBinaryTrie; do
    html="_site/DataStructure/$name.hpp.html"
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
