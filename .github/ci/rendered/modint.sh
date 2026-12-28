PYTHONPATH=.github/ci python3 - "${1:-rendered}" <<'PY'
from check_contest_tools import check

print(check(("Math/ModInt", "batch_inv", "modint/montmort_number_mod",
             "modint/exp_of_formal_power_series_sparse", "modint/binomial_coefficient_prime_mod")))
print(check(("Math/BinomPrimeBatch", "comb", "modint/binomial_coefficient_prime_mod")))
print(check(("Math/SparseFPSExp", "sparse_fps_exp", "modint/exp_of_formal_power_series_sparse")))
PY

# Compare both headers with identical flags and input on this PR runner.
if [[ "$GITHUB_EVENT_NAME" == pull_request && "${1:-rendered}" == rendered ]]; then
    base=779fca71a71759f4c4c1996756a5c3e82707c09d
    dir=$(mktemp -d "$RUNNER_TEMP/sparse-exp.XXXXXX")
    mkdir -p "$dir/Math" "$dir/tests/verify/modint"
    for path in Math/ModInt.hpp Math/SparseFPSExp.hpp tests/verify/modint/yosupo_io.hpp; do
        git show "$base:$path" > "$dir/$path"
    done
    grep -m1 'model name' /proc/cpuinfo
    g++ --version
    for opt in -O2 -O3; do
        g++ -std=c++23 "$opt" -DNDEBUG -I"$dir" benchmarks/sparse_fps_exp.cpp -o "$dir/base"
        g++ -std=c++23 "$opt" -DNDEBUG -I. benchmarks/sparse_fps_exp.cpp -o "$dir/new"
        for mode in base new; do
            echo "sparse-exp $opt $mode"
            "$dir/$mode" > /dev/null
        done
    done
fi
