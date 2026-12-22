# Check public integer math examples and Verify links
for header in is_prime kth_root_integer math; do
  url="${SITE_URL%/}/Math/$header.hpp.html"
  html="$RUNNER_TEMP/$header-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/Math/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq 'tests/verify/integer_math/' "$html"
  echo "$url"
done
