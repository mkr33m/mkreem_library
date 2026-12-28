PYTHONPATH=.github/ci python3 - "${1:-rendered}" <<'PY'
from check_contest_tools import check

for page in [
    ("Math/math", "try_inv_mod", "math/abc357_d"),
    ("Math/crt", "linear_congruence", "math/abc186_e", "math/abc193_e"),
    ("Math/floor_sum", "floor_sum_128", "math/sum_of_floor_of_linear"),
]:
    print(check(page))
PY
