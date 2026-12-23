# Check public Mo examples and Verify links
for page in Mo:abc293_g RollbackMo:staticrmq MoWithUpdates:practice2_b TreeMo:abc014_4; do
  header="Algorithm/${page%:*}.hpp"
  url="${SITE_URL%/}/$header.html"
  html="$RUNNER_TEMP/mo-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/$header" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq "tests/verify/mo/${page#*:}.test.cpp" "$html"
  if [[ "${page%:*}" == Mo ]]; then
    grep -Fq 'mo_range_inversions' "$html"
    grep -Fq 'mo_range_distinct' "$html"
    grep -Fq 'tests/verify/mo/static_range_inversions_query.test.cpp' "$html"
    grep -Fq 'tests/verify/mo/static_range_count_distinct.test.cpp' "$html"
  fi
  echo "$url"
done
