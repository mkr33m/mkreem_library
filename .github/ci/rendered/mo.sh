# Check Mo Verify links
for page in Mo:abc293_g RollbackMo:staticrmq MoWithUpdates:practice2_b TreeMo:abc014_4; do
  html="_site/Algorithm/${page%:*}.hpp.html"
  grep -Fq "tests/verify/mo/${page#*:}.test.cpp" "$html"
  if [[ "${page%:*}" == Mo ]]; then
    grep -Fq 'mo_range_inversions' "$html"
    grep -Fq 'mo_range_distinct' "$html"
    grep -Fq 'tests/verify/mo/static_range_inversions_query.test.cpp' "$html"
    grep -Fq 'tests/verify/mo/static_range_count_distinct.test.cpp' "$html"
  fi
done
