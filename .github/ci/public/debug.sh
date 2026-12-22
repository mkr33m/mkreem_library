# Check both references after deploying
for page in Debug INT128; do
  url="${SITE_URL%/}/Others/$page.hpp.html"
  html="$RUNNER_TEMP/debug-$page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/Others/$page.hpp" "$html"
  grep -Fq '使用例' "$html"
  if [[ "$page" = Debug ]]; then
    grep -Fq 'debug_diff' "$html"
    grep -Fq 'tests/verify/debug/many_aplusb_128bit.test.cpp' "$html"
  fi
  echo "$url"
done
