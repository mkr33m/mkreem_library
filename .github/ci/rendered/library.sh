# Check the rendered reference
python .github/scripts/check_reference.py
grep -Fq 'default_libraries.txt' _site/default_includes.hpp.html
grep -Fq 'tests/verify/geometry/sort_points_by_argument.test.cpp' _site/Geometry/ArgSort.hpp.html
for header in RollingHash DynamicRollingHash DequeRollingHash EditableRollingHash RollingHash2D DynamicRollingHash2D detail/rolling_hash_core; do
  grep -Fq 'tests/verify/rolling_hash/' "_site/String/$header.hpp.html"
done
for header in zeta_mobius bitwise_convolution subset_convolution set_power_series divisor_transform osa_k; do
  grep -Fq 'tests/verify/zeta/' "_site/Math/$header.hpp.html"
done

# Check Aho-Corasick Verify links
for page in AhoCorasick:abc305_g SparseAhoCorasick:abc362_g DynamicAhoCorasick:abc091_b WeightedAhoCorasick:abc268_g; do
  grep -Fq "tests/verify/aho_corasick/${page#*:}.test.cpp" "_site/String/${page%:*}.hpp.html"
done

# Check combinatorial enumeration Verify links
for header in Algorithm/combinatorial_enumeration Math/detail/binom_exact; do
  grep -Fq 'tests/verify/enumeration/' "_site/$header.hpp.html"
done

# Check LIS Verify links
for page in LIS:longest_increasing_subsequence OnlineLIS:abc006_4 RollbackLIS:abc165_f; do
  grep -Fq "tests/verify/lis/${page#*:}.test.cpp" "_site/Algorithm/${page%:*}.hpp.html"
done

# Check Mo Verify links
for page in Mo:abc293_g RollbackMo:staticrmq MoWithUpdates:practice2_b TreeMo:abc014_4; do
  grep -Fq "tests/verify/mo/${page#*:}.test.cpp" "_site/Algorithm/${page%:*}.hpp.html"
done

# Check Doubling Verify links
for header in Algorithm/{Doubling,SparseDoubling,LazyDoubling,BidirectionalDoubling} Graph/{FunctionalGraph,FunctionalGraphMonoid,FunctionalGraphGroup,TreeDoubling}; do
  grep -Fq 'tests/verify/doubling/' "_site/$header.hpp.html"
done

# Check search Verify links
for header in Algorithm/{bisect,exponential_search,ternary_search,fibonacci_search,golden_section_search,unimodal_search,convex_search,detail/unimodal} Math/root_finding; do
  grep -Fq 'tests/verify/search/' "_site/$header.hpp.html"
done

# Check subset enumeration Verify links
for test in submask grouping; do
  grep -Fq "tests/verify/macros/$test.test.cpp" _site/Others/macros.hpp.html
done

# Check factorization and divisor Verify links
for header in detail/factorization prime_factorize_vector prime_factorize_map enum_divisors; do
  grep -Fq 'tests/verify/factorization/' "_site/Math/$header.hpp.html"
done

# Check binomial coefficient Verify links
for header in Binom BinomAnyMod; do
  grep -Fq 'tests/verify/binom/' "_site/Math/$header.hpp.html"
done

# Check Segtree Verify links
for test in point_add_range_sum point_set_range_composite predecessor_problem; do
  grep -Fq "tests/verify/segtree/$test.test.cpp" _site/DataStructure/Segtree.hpp.html
done
