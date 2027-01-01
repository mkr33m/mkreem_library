page=_site/Math/primitive_root.hpp.html
grep -Fq '原始根' "$page"
grep -Fq '使用例' "$page"
grep -Fq 'tests/verify/primitive_root/primitive_root.test.cpp' "$page"
grep -Fq 'Math/primitive_root.hpp.html' _site/index.html
