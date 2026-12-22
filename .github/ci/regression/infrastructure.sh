python tests/test_docs_diff.py
python .github/scripts/test_verify_shards.py
python .github/scripts/test_verify_inputs.py
python .github/scripts/test_regression_shards.py
python .github/scripts/test_batch_prs.py
python .github/scripts/test_ci.py
for script in .github/ci/*.sh .github/ci/*/*.sh; do
    bash -n "$script"
done
