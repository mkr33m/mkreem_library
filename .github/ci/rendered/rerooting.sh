# Check the RerootingDP reference and links to all six Verify programs.
html=_site/DataStructure/RerootingDP.hpp.html
grep -Fq '使用例' "$html"
grep -Fq 'both_sides' "$html"
grep -Fq 'rerooting_built_tree' "$html"
for task in GRL_5_B dp_v abc160_f abc220_f abc222_f abc348_e; do
    grep -Fq "tests/verify/rerooting/$task.test.cpp" "$html"
done
