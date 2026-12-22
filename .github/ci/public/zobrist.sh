# Check the published Zobrist reference and Verify links
for page in ZobristHash:abc250_e DynamicZobristHash:abc224_d; do
  header="${page%:*}"
  url="${SITE_URL%/}/Others/$header.hpp.html"
  html="$RUNNER_TEMP/$header-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/Others/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq "tests/verify/zobrist/${page#*:}.test.cpp" "$html"
  echo "$url"
done
