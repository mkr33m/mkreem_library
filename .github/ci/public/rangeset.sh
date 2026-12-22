# Check the published RangeSet source revision, examples and Verify links
url="${SITE_URL%/}/DataStructure/RangeSet.hpp.html"
html="$RUNNER_TEMP/rangeset-page.html"
curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
grep -Fq "/blob/$GITHUB_SHA/DataStructure/RangeSet.hpp" "$html"
grep -Fq '使用例' "$html"
grep -Fq 'RangeSetOrderStatistic' "$html"
grep -Fq 'Verified with' "$html"
for name in abc256_d abc330_e predecessor_problem ordered_set; do
  grep -Fq "tests/verify/rangeset/$name.test.cpp" "$html"
done
echo "$url"
