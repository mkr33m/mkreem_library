# Check the quotient range reference and its Verify links.
html="_site/Math/quotient_range.hpp.html"
for term in '使用例' 'Verified with' floor_ranges ceil_ranges joint_quotient_ranges sum_quotients QuotientTable; do
    grep -Fq "$term" "$html"
done
for problem in abc132_f abc172_d abc230_e abc296_d jsc2021_c; do
    grep -Fq "tests/verify/quotient_range/$problem.test.cpp" "$html"
done
