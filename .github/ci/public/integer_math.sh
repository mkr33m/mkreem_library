# Check public integer math examples and Verify links
for page in is_prime:enumerate_primes math:kth_root_integer; do
  header="${page%:*}"
  url="${SITE_URL%/}/Math/$header.hpp.html"
  html="$RUNNER_TEMP/$header-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/Math/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq "tests/verify/integer_math/${page#*:}.test.cpp" "$html"
  echo "$url"
done
