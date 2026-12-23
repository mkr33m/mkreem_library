for header in Algorithm/DynamicDoubling Graph/DynamicFunctionalGraph; do
    html="_site/$header.hpp.html"
    grep -Fq '使用例' "$html"
    grep -Fq 'tests/verify/doubling/point_set_range_composite.test.cpp' "$html"
done
for problem in abc225_d abc357_e; do
    grep -Fq "tests/verify/doubling/$problem.test.cpp" "_site/Graph/DynamicFunctionalGraph.hpp.html"
done
