# Check the TopkSumStructure reference and Verify links
html=_site/DataStructure/TopkSumStructure.hpp.html
for name in IndexedMaxTopkSum StaticMaxTopkSum CompressedTopkSum MedianSum; do
  grep -Fq "$name" "$html"
done
for task in abc281_e abc306_e abc234_d abc127_f abc287_g double_ended_priority_queue; do
  grep -Fq "tests/verify/topk/$task.test.cpp" "$html"
done
grep -Fq '絶対偏差' "$html"
grep -Fq 'https://atcoder.jp/contests/abc281/tasks/abc281_e' "$html"
