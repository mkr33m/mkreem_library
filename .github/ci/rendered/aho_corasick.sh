for name in AhoCorasick SparseAhoCorasick; do
    page="_site/String/$name.hpp.html"
    for term in '使用例' 'Verified with' 'tests/verify/aho_corasick/'; do
        grep -Fq "$term" "$page"
    done
done
for term in build_links count_containing_all aho_corasick.test.cpp abc419_f.test.cpp; do
    grep -Fq "$term" "_site/String/AhoCorasick.hpp.html"
done
grep -Fq 'abc362_g.test.cpp' "_site/String/SparseAhoCorasick.hpp.html"
