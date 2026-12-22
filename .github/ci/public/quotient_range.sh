# Check the published quotient range reference and its Verify links.
url="${SITE_URL%/}/Math/quotient_range.hpp.html"
html="$RUNNER_TEMP/quotient_range-page.html"
curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
grep -Fq "/blob/$GITHUB_SHA/Math/quotient_range.hpp" "$html"
for term in '使用例' 'Verified with' floor_ranges ceil_ranges joint_quotient_ranges sum_quotients QuotientTable; do
    grep -Fq "$term" "$html"
done
for problem in abc132_f abc172_d abc230_e abc296_d jsc2021_c; do
    grep -Fq "tests/verify/quotient_range/$problem.test.cpp" "$html"
done
echo "$url"
