"""Check examples, source revisions and Verify links in the built or deployed reference."""

from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import subprocess
import sys

PAGES = [
    ("Algorithm/Compression", "compress_with_values", "array_tools/abc213_c"),
    ("Algorithm/Inversion", "min_adjacent_swaps", "array_tools/abc190_f"),
    ("Algorithm/MonotonicStack", "prev_greater", "array_tools/abc359_e"),
    ("Algorithm/RunLengthEncoding", "run_length_encode", "array_tools/abc259_c"),
    ("Algorithm/SlidingWindow", "sliding_min", "array_tools/abc352_d"),
    ("DataStructure/DynamicSegtree", "max_right", "segment_variants/point_set_range_composite"),
    ("DataStructure/FenwickTree", "RangeAddFenwick", "array_tools/abc340_e", "array_tools/point_add_range_sum"),
    ("DataStructure/LazySegtree", "RangeFlip", "segment_variants/abc322_f", "segment_variants/range_affine_range_sum"),
    ("DataStructure/PersistentSegtree", "copy_range", "segment_variants/range_kth_smallest"),
    ("DataStructure/SegmentTreeBeats", "chmax", "segment_variants/range_chmin_chmax_add_range_sum"),
    ("DataStructure/SparseTable", "SparseTable", "array_tools/staticrmq"),
    ("Graph/BipartiteMatching", "minimum_vertex_cover", "graph_extensions/bipartitematching"),
    ("Graph/Graph", "topological_sort", "connectivity_geometry/scc", "graph_extensions/cycle_detection", "graph_extensions/cycle_detection_undirected", "graph_extensions/minimum_spanning_tree", "graph_extensions/shortest_path"),
    ("Graph/Lowlink", "bridge_ids", "graph_extensions/two_edge_connected_components"),
    ("Math/XorBasis", "kth_smallest", "strings_basis/abc283_g"),
    ("String/EditDistance", "edit_distance_bounded", "strings_basis/DPL_1_E", "strings_basis/abc386_f"),
    ("String/Grid", "count_shortest_paths", "array_tools/abc383_c"),
    ("String/LCS", "lcs_length", "strings_basis/ALDS1_10_C"),
    ("String/Manacher", "is_palindrome", "strings_basis/enumerate_palindromes"),
    ("String/Trie", "count_prefix", "strings_basis/abc353_e"),
    ("Graph/EulerTourIndex", "for_each_path", "tree_features/vertex_set_path_composite"),
    ("Graph/Tree", "read_parents", "tree/vertex_add_subtree_sum"),
    ("Graph/LCA", "is_ancestor", "tree_features/lca"),
    ("Graph/VirtualTree", "edge_weight", "tree_features/lca"),
    ("Graph/CentroidDecomposition", "for_each_ancestor", "tree_features/vertex_add_range_contour_sum_on_tree"),
    ("Graph/OfflineDynamicConnectivity", "query_sum", "connectivity_geometry/dynamic_graph_vertex_add_component_sum"),
    ("DataStructure/ImplicitTreap", "prod_reverse", "sequence_features/dynamic_sequence_range_affine_range_sum"),
    ("DataStructure/SWAG", "DequeAggregation", "sequence_features/queue_operate_all_composite", "sequence_features/deque_operate_all_composite"),
    ("DataStructure/DynamicSegtree2D", "all_prod", "segtree2d/point_add_rectangle_sum"),
    ("DataStructure/LazySegtree_arith", "apply_idx", "ds_features/DSL_2_I"),
    ("DataStructure/LazySegtree_arith_add", "apply_idx", "ds_features/DSL_2_G"),
    ("String/SparseTrie", "count_prefix", "ds_features/ALDS1_4_C"),
    ("Geometry/geometry", "cross_point"),
    ("Geometry/geometry_integer", "convex_contains", "connectivity_geometry/abc296_g", "geometry/abc181_c"),
    ("Others/macros", "tbit", "macros/submask"),
    ("Others/FastIO", "FastInput.hpp.html", "fast_io/many_aplusb"),
    ("Others/FastInput", "input", "input/unionfind"),
    ("Others/Input", "input", "connectivity_geometry/scc"),
]


def check(entry):
    header, api, *tests = entry
    page = f"{header}.hpp.html"
    revision = os.environ["GITHUB_SHA"]
    if sys.argv[1] == "public":
        url = f"{os.environ['SITE_URL'].rstrip('/')}/{page}"
        html = subprocess.check_output([
            "curl", "--fail", "--silent", "--show-error", "--retry", "3",
            "--max-time", "20", f"{url}?revision={revision}",
        ]).decode("utf-8")
    else:
        url = f"_site/{page}"
        html = Path(url).read_text(encoding="utf-8")
    expected = [f"/blob/{revision}/{header}.hpp", "使用例", api, "Verified with"]
    expected.extend(f"tests/verify/{test}.test.cpp" for test in tests)
    if header in ("Geometry/geometry", "Geometry/geometry_integer"):
        expected.append("is_collinear")
    if header == "Geometry/geometry":
        expected.append("(p + q) / 2.0")
    if header == "Others/Input":
        expected.extend(["VI3(a, b, c, n)", "VI4(a, b, c, d, n)", "INPUT_FASTIO",
                         "Others/INT128.hpp.html", "Others/FastIO.hpp.html",
                         "Others/FastInput.hpp.html", "tests/verify/input/unionfind.test.cpp"])
    if missing := [item for item in expected if item not in html]:
        raise ValueError(f"{url} is missing {missing}")
    return f"{url}  {api}  {len(tests)} Verify links"


if __name__ == "__main__":
    with ThreadPoolExecutor(max_workers=4) as workers:
        for result in workers.map(check, PAGES):
            print(result)
