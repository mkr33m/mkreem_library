# Check the public ArgSort example and Verify link
url="${SITE_URL%/}/Geometry/ArgSort.hpp.html"
html="$RUNNER_TEMP/arg-sort-page.html"
curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
grep -Fq "/blob/$GITHUB_SHA/Geometry/ArgSort.hpp" "$html"
grep -Fq '使用例' "$html"
grep -Fq 'arg_sort_index' "$html"
grep -Fq 'Verified with' "$html"
grep -Fq 'tests/verify/geometry/sort_points_by_argument.test.cpp' "$html"
echo "$url"

# Check public matrix pages and Verify links
for header in Math/{Matrix,LinearAlgebra,MatrixProduct,MatrixPower,BinaryMatrix,StaticMatrix,SparseMatrix} Others/Ops; do
  url="${SITE_URL%/}/$header.hpp.html"
  html="$RUNNER_TEMP/matrix-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq 'tests/verify/matrix/' "$html"
  echo "$url"
  grep -m 1 '<h1' "$html"
done

# Check public transform pages and Verify links
for header in zeta_mobius bitwise_convolution subset_convolution set_power_series divisor_transform osa_k; do
  url="${SITE_URL%/}/Math/$header.hpp.html"
  html="$RUNNER_TEMP/transform-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/Math/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq 'tests/verify/zeta/' "$html"
  echo "$url"
  grep -m 1 '<h1' "$html"
done

# Check public rolling hash pages and Verify links
for header in RollingHash DynamicRollingHash DequeRollingHash EditableRollingHash RollingHash2D DynamicRollingHash2D detail/rolling_hash_core; do
  url="${SITE_URL%/}/String/$header.hpp.html"
  html="$RUNNER_TEMP/rolling-hash-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/String/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq 'tests/verify/rolling_hash/' "$html"
  echo "$url"
  grep -m 1 '<h1' "$html"
done

# Check public enumeration examples and Verify links
for header in Algorithm/combinatorial_enumeration Math/detail/binom_exact; do
  url="${SITE_URL%/}/$header.hpp.html"
  html="$RUNNER_TEMP/enumeration-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq 'tests/verify/enumeration/' "$html"
  echo "$url"
done

# Check public LIS examples and Verify links
for page in LIS:longest_increasing_subsequence OnlineLIS:abc006_4 RollbackLIS:abc165_f; do
  header="Algorithm/${page%:*}.hpp"
  url="${SITE_URL%/}/$header.html"
  html="$RUNNER_TEMP/lis-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/$header" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq "tests/verify/lis/${page#*:}.test.cpp" "$html"
  echo "$url"
  grep -m 1 '<h1' "$html"
done

# Check public Mo examples and Verify links
for page in Mo:abc293_g RollbackMo:staticrmq MoWithUpdates:practice2_b TreeMo:abc014_4; do
  header="Algorithm/${page%:*}.hpp"
  url="${SITE_URL%/}/$header.html"
  html="$RUNNER_TEMP/mo-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/$header" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq "tests/verify/mo/${page#*:}.test.cpp" "$html"
  echo "$url"
done

# Check public Doubling pages and Verify links
for header in Algorithm/{Doubling,SparseDoubling,LazyDoubling,BidirectionalDoubling} Graph/{FunctionalGraph,FunctionalGraphMonoid,FunctionalGraphGroup,TreeDoubling}; do
  url="${SITE_URL%/}/$header.hpp.html"
  html="$RUNNER_TEMP/doubling-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq 'tests/verify/doubling/' "$html"
  echo "$url"
done

# Check public search pages and Verify links
for header in Algorithm/{bisect,exponential_search,ternary_search,fibonacci_search,golden_section_search,unimodal_search,convex_search,detail/unimodal} Math/root_finding; do
  url="${SITE_URL%/}/$header.hpp.html"
  html="$RUNNER_TEMP/search-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq 'tests/verify/search/' "$html"
  echo "$url"
done

# Check public factorization examples and Verify links
for header in Math/{prime_factorize_vector,prime_factorize_map,enum_divisors,detail/factorization}; do
  url="${SITE_URL%/}/$header.hpp.html"
  html="$RUNNER_TEMP/factorization-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq 'tests/verify/factorization/' "$html"
  if [ "$header" = Math/detail/factorization ]; then
    grep -Fq '18446744073709551557' "$html"
    grep -Fq 'prime_factorize_vector.hpp.html' "$html"
  else
    grep -Fq '1000000009' "$html"
    grep -Fq 'detail/factorization.hpp.html' "$html"
  fi
  echo "$url"
done

# Check public binomial coefficient pages and Verify links
for header in Math/{Binom,BinomAnyMod}; do
  url="${SITE_URL%/}/$header.hpp.html"
  html="$RUNNER_TEMP/binom-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/$header.hpp" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq 'tests/verify/binom/' "$html"
  echo "$url"
done

# Check public Segtree reference and Verify links
url="${SITE_URL%/}/DataStructure/Segtree.hpp.html"
html="$RUNNER_TEMP/segtree-page.html"
curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
grep -Fq "/blob/$GITHUB_SHA/DataStructure/Segtree.hpp" "$html"
grep -Fq '使用例' "$html"
grep -Fq 'Verified with' "$html"
for test in point_add_range_sum point_set_range_composite predecessor_problem; do
  grep -Fq "tests/verify/segtree/$test.test.cpp" "$html"
done
echo "$url"

# Check public Aho-Corasick examples and Verify links
for page in AhoCorasick:abc305_g SparseAhoCorasick:abc362_g DynamicAhoCorasick:abc091_b WeightedAhoCorasick:abc268_g; do
  header="String/${page%:*}.hpp"
  url="${SITE_URL%/}/$header.html"
  html="$RUNNER_TEMP/aho-corasick-page.html"
  curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
  grep -Fq "/blob/$GITHUB_SHA/$header" "$html"
  grep -Fq '使用例' "$html"
  grep -Fq 'Verified with' "$html"
  grep -Fq "tests/verify/aho_corasick/${page#*:}.test.cpp" "$html"
  echo "$url"
  grep -m 1 '<h1' "$html"
done
