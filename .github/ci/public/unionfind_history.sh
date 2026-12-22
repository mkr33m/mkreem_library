# Confirm the published implementations, usage sections and direct Verify links.
for item in RollbackUnionFind:rollback PartiallyPersistentUnionFind:partial \
  PersistentUnionFind:persistent \
  GraphUnionFind:abc292_d UnionFindWithData:abc277_d; do
  header="${item%:*}"
  url="${SITE_URL%/}/DataStructure/$header.hpp.html"
  html="$RUNNER_TEMP/$header-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/DataStructure/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq "tests/verify/unionfind_history/${item#*:}.test.cpp" "$html"
  grep -Fq 'Verified with' "$html"
  echo "$url"
  grep -m 1 '<h1' "$html"
done
