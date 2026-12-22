for name in SuffixArray GeneralizedSuffixArray; do
    page="_site/String/$name.hpp.html"
    grep -Fq "使用例" "$page"
    grep -Fq "Verified with" "$page"
    grep -Fq "tests/verify/suffix_array/" "$page"
done
grep -Fq 'kth_substring' _site/String/SuffixArray.hpp.html
grep -Fq 'longest_common_substring' _site/String/GeneralizedSuffixArray.hpp.html
