# Check integer math Verify links
for header in is_prime kth_root_integer math; do
  grep -Fq 'tests/verify/integer_math/' "_site/Math/$header.hpp.html"
done
