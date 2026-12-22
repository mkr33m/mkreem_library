for name in SuffixArray GeneralizedSuffixArray; do
    url="${SITE_URL%/}/String/$name.hpp.html"
    page="$RUNNER_TEMP/$name.html"
    curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$page"
    for term in "/blob/$GITHUB_SHA/String/$name.hpp" '使用例' 'Verified with' 'tests/verify/suffix_array/'; do
        grep -Fq "$term" "$page"
    done
    echo "$url"
done
grep -Fq 'kth_substring' "$RUNNER_TEMP/SuffixArray.html"
grep -Fq 'longest_common_substring' "$RUNNER_TEMP/GeneralizedSuffixArray.html"
