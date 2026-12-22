for entry in MP:prefix_counts:abc398_f OnlineMP:longest_border:zalgorithm RollbackMP:rollback:abc328_d BorderTree:max_border_leq:abc141_e KMPAutomaton:transition_matrix:abc150_b; do
    IFS=: read -r name term problem <<< "$entry"
    html="_site/String/$name.hpp.html"
    grep -Fq '使用例' "$html"
    grep -Fq "$term" "$html"
    grep -Fq "tests/verify/mp/$problem.test.cpp" "$html"
done
