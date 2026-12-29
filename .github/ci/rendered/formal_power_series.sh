PYTHONPATH=.github/ci python3 - "${1:-rendered}" <<'PY'
from check_contest_tools import check

print(check((
    "Math/FormalPowerSeries", "taylor_shift",
    "fps/inv_of_formal_power_series",
    "fps/log_of_formal_power_series",
    "fps/exp_of_formal_power_series",
    "fps/pow_of_formal_power_series",
    "fps/sqrt_of_formal_power_series",
    "fps/division_of_polynomials",
    "fps/polynomial_taylor_shift",
    "fps/product_of_polynomial_sequence",
)))
PY
