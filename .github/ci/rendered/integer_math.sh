# Check integer math Verify links
test ! -e _site/Math/kth_root_integer.hpp.html
grep -Fq 'tests/verify/integer_math/enumerate_primes.test.cpp' _site/Math/is_prime.hpp.html
grep -Fq 'tests/verify/integer_math/kth_root_integer.test.cpp' _site/Math/math.hpp.html
grep -Fq 'kth_root_integer_ceil' _site/Math/math.hpp.html
