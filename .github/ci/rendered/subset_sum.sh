PYTHONPATH=.github/ci python3 - "${1:-rendered}" <<'PY'
from check_contest_tools import check

print(check(("Algorithm/SubsetSum", "subset_sum_indices", "subset_sum/ALDS1_5_A",
             "subset_sum/abc204_d", "subset_sum/abc240_c")))
PY
