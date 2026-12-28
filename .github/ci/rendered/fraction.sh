PYTHONPATH=.github/ci python3 - "${1:-rendered}" <<'PY'
from check_contest_tools import check

for page in [
    ("Math/Fraction", "limit_denominator", "fraction/abc333_g", "fraction/sort_points_by_argument"),
    ("Math/FractionCompare", "fraction_argsort", "fraction/abc308_c", "fraction/sort_points_by_argument"),
    ("Math/SternBrocot", "approximate", "fraction/stern_brocot", "fraction/rational_approximation"),
]:
    print(check(page))
PY
