# Check generated examples, operations and linked verification tests.
grep -Fq '使用例' _site/DataStructure/UnionFind.hpp.html
grep -Fq 'merge_info' _site/DataStructure/UnionFind.hpp.html
grep -Fq 'tests/verify/unionfind/unionfind.test.cpp' _site/DataStructure/UnionFind.hpp.html
grep -Fq '使用例' _site/DataStructure/UF_ComponentSum.hpp.html
grep -Fq 'merge_with' _site/DataStructure/UF_ComponentSum.hpp.html
grep -Fq 'tests/verify/unionfind/range_parallel_unionfind.test.cpp' _site/DataStructure/UF_ComponentSum.hpp.html
