# Temporary PR measurement on an isolated runner. No timing threshold.
if [[ ${GITHUB_HEAD_REF:-} == perf/matrix-checker-kernels ]]; then
    git fetch --no-tags --depth=1 origin 484c3d931dba41afd2834566afc104034a124b9a
    python .github/scripts/benchmark_matrix_tuning.py
fi
