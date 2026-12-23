for name in WaveletMatrix WaveletMatrixSum DynamicWaveletMatrix; do
    url="${SITE_URL%/}/DataStructure/$name.hpp.html"
    html="$RUNNER_TEMP/wavelet-$name.html"
    curl --fail --silent --show-error --retry 3 --max-time 20 "$url?revision=$GITHUB_SHA" -o "$html"
    grep -Fq "/blob/$GITHUB_SHA/DataStructure/$name.hpp" "$html"
    echo "$url"
    grep -Fq '使用例' "$html"
    grep -Fq 'Verified with' "$html"
    case "$name" in
        WaveletMatrix)
            grep -Fq 'kth_smallest_batch' "$html"
            grep -Fq 'count_batch' "$html"
            problems="abc364_d range_kth_smallest static_range_count_distinct static_range_frequency" ;;
        WaveletMatrixSum)
            grep -Fq 'RectangleSum' "$html"
            grep -Fq 'count_sum_le_batch' "$html"
            grep -Fq 'sum_batch' "$html"
            problems="abc281_e abc339_g point_add_rectangle_sum rectangle_sum static_range_sum_with_upper_bound" ;;
        DynamicWaveletMatrix)
            grep -Fq 'insert' "$html"
            problems="point_set_range_frequency" ;;
    esac
    for problem in $problems; do
        grep -Fq "tests/verify/wavelet_matrix/$problem.test.cpp" "$html"
    done
done
