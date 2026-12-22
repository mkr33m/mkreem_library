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
  if [[ "$header" == math ]]; then
    for problem in abc121_d abc169_b abc334_b abc336_c; do
      grep -Fq "tests/verify/integer_math/$problem.test.cpp" "$html"
    done
  fi
  echo "$url"
done
