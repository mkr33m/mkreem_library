# Check all five deployed headers at the published revision
for item in Potentialized_UnionFind:unionfind_with_potential_non_commutative_group \
  RollbackPotentializedUnionFind:rollback PartiallyPersistentPotentializedUnionFind:partial \
  BipartiteUnionFind:abc327_d PotentializedUnionFindWithData:abc120_d; do
  header="${item%:*}"
  url="${SITE_URL%/}/DataStructure/$header.hpp.html"
  html="$RUNNER_TEMP/$header-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/DataStructure/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq "tests/verify/potentialized_unionfind/${item#*:}.test.cpp" "$html"
  echo "$url"
done
