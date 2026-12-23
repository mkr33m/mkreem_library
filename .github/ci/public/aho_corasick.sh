for name in AhoCorasick SparseAhoCorasick; do
    url="${SITE_URL%/}/String/$name.hpp.html"
    page="$RUNNER_TEMP/$name.html"
    curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$page"
    for term in "/blob/$GITHUB_SHA/String/$name.hpp" '使用例' 'Verified with' 'tests/verify/aho_corasick/'; do
        grep -Fq "$term" "$page"
    done
    echo "$url"
done
for term in build_links count_containing_all aho_corasick.test.cpp abc419_f.test.cpp; do
    grep -Fq "$term" "$RUNNER_TEMP/AhoCorasick.html"
done
grep -Fq 'abc362_g.test.cpp' "$RUNNER_TEMP/SparseAhoCorasick.html"
