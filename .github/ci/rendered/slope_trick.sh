PYTHONPATH=.github/ci python3 - "${1:-rendered}" <<'PY'
from check_contest_tools import check

print(check(("DataStructure/SlopeTrick", "add_abs", "slope_trick/abc127_f",
             "slope_trick/abc217_h", "slope_trick/arc070_e",
             "slope_trick/min_plus_convolution_convex_convex")))
PY
