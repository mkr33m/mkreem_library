PYTHONPATH=.github/ci python3 - "${1:-rendered}" <<'PY'
from check_contest_tools import check

print(check(("Algorithm/parallel_binary_search", "parallel_binary_search_rollback",
             "parallel_binary_search/agc002_d", "parallel_binary_search/range_kth_smallest")))
PY
