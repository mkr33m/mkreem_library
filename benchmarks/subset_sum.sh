#!/usr/bin/env bash
# From the repository root. No third-party files are installed in the tree.
set -euo pipefail
tmp=$(mktemp -d "${RUNNER_TEMP:-/tmp}/subset-sum.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
base=595c68103ff75059c696cb8baab0fe2bcbd82691
ref=8156415080e3c1bd9b7a8668be898829efa1853d
get() {
    curl --retry 3 --max-time 30 -fsSL "https://raw.githubusercontent.com/$1/$2/$3" -o "$4"
}
get mkr33m/mkreem_library "$base" Algorithm/SubsetSum.hpp "$tmp/before.hpp"
sed -e 's,MKREEM_SUBSET_SUM_HPP,OLD_SUBSET_SUM_HPP,g' -e 's,subset_sum,old_subset_sum,g' \
    -e 's,\.\./DataStructure/,DataStructure/,' "$tmp/before.hpp" > "$tmp/baseline.hpp"

mkdir -p "$tmp"/{knapsack,ds,enumerate}
for file in my_template.hpp knapsack/subset_sum.hpp ds/bit_array.hpp enumerate/bits.hpp; do
    get maspypy/library "$ref" "$file" "$tmp/$file"
done
# Use identical optimization flags for all three implementations.
sed -i '/^#pragma GCC /d' "$tmp/my_template.hpp"
cat > "$tmp/ref.cpp" <<'CPP'
#include "my_template.hpp"
#include "knapsack/subset_sum.hpp"
std::vector<int> reference_indices(std::vector<int>& values, int target) {
    return subset_sum(values, target);
}
CPP
cxx=${CXX:-g++}
read -ra flags <<< "${CXXFLAGS:--O3 -march=native}"
"$cxx" --version | head -n 1
grep -m1 'model name' /proc/cpuinfo || true
echo "SS flags ${flags[*]} -std=c++17 -DNDEBUG, base $base, reference $ref"
"$cxx" -std=c++17 -DNDEBUG "${flags[@]}" -I. -I"$tmp" \
    -x c++ benchmarks/subset_sum.cpp.in "$tmp/ref.cpp" -o "$tmp/bench"
"$tmp/bench"
