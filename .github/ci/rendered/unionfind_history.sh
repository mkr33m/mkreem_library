# Check each new page and the Verify links generated for it.
for item in RollbackUnionFind:rollback PartiallyPersistentUnionFind:partial \
  PartiallyPersistentUnionFind:agc002_d PersistentUnionFind:persistent \
  GraphUnionFind:abc292_d UnionFindWithData:abc277_d; do
  html="_site/DataStructure/${item%:*}.hpp.html"
  grep -Fq "tests/verify/unionfind_history/${item#*:}.test.cpp" "$html"
  if [[ -f "docs/${item%:*}.md" ]]; then grep -Fq '使用例' "$html"; fi
done
