# Check the default headers, the explicit UnionFind example and the INT128 link.
url="${SITE_URL%/}/default_includes.hpp.html"
html="$RUNNER_TEMP/default-includes.html"
curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
grep -Fq "/blob/$GITHUB_SHA/default_includes.hpp" "$html"
for header in Others/{Debug,Input,macros} DataStructure/UnionFind; do
  grep -Fq "$header.hpp" "$html"
done
grep -Fq 'Others/INT128.hpp.html' "$html"
grep -Fq 'Others/FastInput.hpp.html' "$html"
echo "$url"
