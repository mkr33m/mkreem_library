python tests/test_docs_diff.py
python .github/scripts/test_verify_shards.py
for script in .github/ci/*.sh .github/ci/*/*.sh; do
    bash -n "$script"
done
