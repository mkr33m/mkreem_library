for header in Algorithm/DynamicDoubling Graph/DynamicFunctionalGraph; do
    url="${SITE_URL%/}/$header.hpp.html"
    html="$RUNNER_TEMP/dynamic-doubling-page.html"
    curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
    grep -Fq "/blob/$GITHUB_SHA/$header.hpp" "$html"
    grep -Fq '使用例' "$html"
    grep -Fq 'Verified with' "$html"
    grep -Fq 'tests/verify/doubling/point_set_range_composite.test.cpp' "$html"
    if [[ "$header" == Graph/* ]]; then
        for problem in abc225_d abc357_e; do
            grep -Fq "tests/verify/doubling/$problem.test.cpp" "$html"
        done
    fi
    echo "$url"
done
