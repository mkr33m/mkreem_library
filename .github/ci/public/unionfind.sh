# Check both published pages against this exact revision.
for page in UnionFind:unionfind UF_ComponentSum:range_parallel_unionfind; do
  header="${page%:*}"
  url="${SITE_URL%/}/DataStructure/$header.hpp.html"
  html="$RUNNER_TEMP/$header-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/DataStructure/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  if [[ "$header" == UnionFind ]]; then
    grep -Fq 'merge_info' "$html"
  else
    grep -Fq 'merge_with' "$html"
  fi
  grep -Fq "tests/verify/unionfind/${page#*:}.test.cpp" "$html"
  echo "$url"
  grep -m 1 '<h1' "$html"
done
