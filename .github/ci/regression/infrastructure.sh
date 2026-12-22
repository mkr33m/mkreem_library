python tests/test_docs_diff.py
python .github/scripts/test_docs_plan.py
python .github/scripts/test_lint_docs.py
python .github/scripts/test_docs_review.py
python .github/scripts/test_verify_shards.py
python .github/scripts/test_verify_inputs.py
python .github/scripts/test_regression_shards.py
python .github/scripts/test_batch_prs.py
python .github/scripts/test_ci.py
python .github/scripts/test_fast_docs.py
ruby .github/scripts/test_parallel_pages.rb
ruby .github/scripts/test_reference_cache.rb
for script in .github/ci/*.sh .github/ci/*/*.sh; do
    bash -n "$script"
done
