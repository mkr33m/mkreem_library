# 本番で公開された HTML を取得し、ビルド時と同じ項目を確認する。
export EULER_HTML_ROOT
EULER_HTML_ROOT=$(mktemp -d "$RUNNER_TEMP/euler-tour.XXXXXX")
for page in EulerTour EulerTourIndex EulerTour_Monoid EulerTour_Group EulerTour_AbelianGroup EulerTour_Lazy; do
    url="${SITE_URL%/}/Graph/$page.hpp.html"
    curl --fail --silent --show-error --retry 3 --max-time 30 \
        "$url?revision=$GITHUB_SHA" -o "$EULER_HTML_ROOT/$page.hpp.html"
    echo "$url"
done
bash -euo pipefail .github/ci/rendered/euler_tour.sh
