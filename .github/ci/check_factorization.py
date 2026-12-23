"""Check the shared divisor page alongside the public APIs covered by library.sh."""
from check_contest_tools import check

print(check(("Math/detail/divisors", "enum_divisors.hpp.html", "factorization/abc180_c")))
