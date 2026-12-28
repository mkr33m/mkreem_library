PYTHONPATH=.github/ci python3 - "${1:-rendered}" <<'PY'
from check_contest_tools import check

print(check(("Math/ModInt", "batch_inv", "modint/montmort_number_mod",
             "modint/exp_of_formal_power_series_sparse", "modint/binomial_coefficient_prime_mod")))
PY
