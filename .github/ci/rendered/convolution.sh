PYTHONPATH=.github/ci python3 - "${1:-rendered}" <<'PY'
from check_contest_tools import check

print(check((
    "Math/convolution", "convolution_ll",
    "convolution/convolution_mod",
    "convolution/convolution_mod_1000000007",
    "convolution/multiplication_of_big_integers",
)))
PY
