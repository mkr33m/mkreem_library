PYTHONPATH=.github/ci python3 - "${1:-rendered}" <<'PY'
from check_contest_tools import check

for page in [
    ("Math/Fraction", "limit_denominator", "fraction/abc333_g"),
    ("Math/FractionCompare", "fraction_argsort", "fraction/abc308_c"),
    ("Math/SternBrocot", "approximate", "fraction/stern_brocot", "fraction/rational_approximation"),
]:
    print(check(page))
PY
