url="${SITE_URL%/}/"
html="$RUNNER_TEMP/library-search.html"
curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
grep -Fq 'id="library-query"' "$html"
grep -Fq 'search.hidden = false' "$html"
grep -Fq '並列二分探索' "$html"
grep -Fq 'data-path="DataStructure/LazySegtree.hpp"' "$html"
grep -Fq "href=\"${url}DataStructure/LazySegtree.hpp\"" "$html"
grep -Fq 'Verification Files' "$html"
echo "Confirmed library search and LazySegtree link at $url"

grep -Fq '重複組合せ' "$html"
for header in Math/Binom Algorithm/combinatorial_enumeration DataStructure/LazySegtree; do
    page="${url}${header}.hpp.html"
    curl --fail --silent --show-error --retry 3 --max-time 20 "$page?revision=$GITHUB_SHA" -o "$html"
    grep -Fq "/blob/$GITHUB_SHA/$header.hpp" "$html"
    grep -Fq 'aria-label="このページ内を検索"' "$html"
    grep -Fq 'aria-label="次の一致"' "$html"
    grep -Fq "href=\"$url\" title=\"ライブラリ一覧で検索\"" "$html"
    grep -Fq 'CSS.highlights.set("page-current"' "$html"
    if [[ "$header" == Math/Binom ]]; then
        grep -Fq 'hom(n, k)' "$html"
        bash -euo pipefail .github/ci/rendered/page_search.sh "$html"
    fi
    echo "Confirmed page search at $page"
done
