# Check live examples, revisions and Verify links.
for page in DataStructure/Imos2D DataStructure/PrefixSum2D Others/GridRect; do
  url="${SITE_URL%/}/$page.hpp.html"
  html="$RUNNER_TEMP/grid-sums-${page##*/}.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/$page.hpp" "$html"
  grep -Fq '使用例' "$html"
  case "$page" in
    DataStructure/Imos2D)
      grep -Fq 'for_each_cell' "$html"
      grep -Fq 'to_prefix' "$html"
      grep -Fq 'tests/verify/grid/typical90_ab.test.cpp' "$html"
      grep -Fq 'tests/verify/grid/abc434_d.test.cpp' "$html" ;;
    DataStructure/PrefixSum2D)
      grep -Fq 'sum_periodic' "$html"
      grep -Fq 'for_each_window' "$html"
      grep -Fq 'tests/verify/grid/abc005_4.test.cpp' "$html"
      grep -Fq 'tests/verify/grid/abc331_d.test.cpp' "$html" ;;
    Others/GridRect)
      grep -Fq 'from_1based' "$html" ;;
  esac
  echo "$url"
done
