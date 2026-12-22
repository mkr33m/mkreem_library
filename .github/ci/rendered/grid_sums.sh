# Check the rectangle helpers and their Verify links.
for page in DataStructure/Imos2D DataStructure/PrefixSum2D Others/GridRect; do
  html="_site/$page.hpp.html"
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
done
