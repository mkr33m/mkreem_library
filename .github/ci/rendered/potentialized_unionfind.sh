# Check usage sections and direct Verify links
for item in Potentialized_UnionFind:DSL_1_B Potentialized_UnionFind:unionfind_with_potential \
  Potentialized_UnionFind:unionfind_with_potential_non_commutative_group \
  RollbackPotentializedUnionFind:rollback PartiallyPersistentPotentializedUnionFind:partial \
  BipartiteUnionFind:abc327_d PotentializedUnionFindWithData:abc120_d; do
  html="_site/DataStructure/${item%:*}.hpp.html"
  grep -Fq '使用例' "$html"
  grep -Fq "tests/verify/potentialized_unionfind/${item#*:}.test.cpp" "$html"
done
