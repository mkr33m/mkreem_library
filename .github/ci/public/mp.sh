for entry in MP:prefix_counts:abc398_f OnlineMP:longest_border:zalgorithm RollbackMP:rollback:abc328_d BorderTree:max_border_leq:abc141_e KMPAutomaton:transition_matrix:abc150_b; do
    IFS=: read -r name term problem <<< "$entry"
    url="${SITE_URL%/}/String/$name.hpp.html"
    html="$RUNNER_TEMP/mp-$name.html"
    curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
    grep -Fq "/blob/$GITHUB_SHA/String/$name.hpp" "$html"
    echo "$url"
    grep -Fq '使用例' "$html"
    grep -Fq "$term" "$html"
    grep -Fq "tests/verify/mp/$problem.test.cpp" "$html"
done
