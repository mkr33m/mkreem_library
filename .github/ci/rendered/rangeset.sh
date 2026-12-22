# Check the RangeSet reference and all four Verify links
html="_site/DataStructure/RangeSet.hpp.html"
grep -Fq '使用例' "$html"
grep -Fq 'RangeSetOrderStatistic' "$html"
grep -Fq 'Verified with' "$html"
for name in abc256_d abc330_e predecessor_problem ordered_set; do
  grep -Fq "tests/verify/rangeset/$name.test.cpp" "$html"
done
