"""Verify the new reference entries and the links to their test cases."""
from concurrent.futures import ThreadPoolExecutor

from check_contest_tools import check

PAGES = [
    ("Algorithm/Array", "occurrence_positions", "contest_array/abc248_d"),
    ("Algorithm/OccurrenceIndex", "OccurrenceIndex", "occurrence_index/abc235_c",
     "occurrence_index/abc381_e", "occurrence_index/static_range_frequency"),
    ("Algorithm/Permutation", "inverse_permutation", "contest_array/abc217_c"),
    ("DataStructure/PrefixSum", "sum_periodic", "contest_array/static_range_sum"),
    ("DataStructure/Imos", "add_arithmetic", "contest_array/abc014_c"),
    ("DataStructure/FenwickTree", "add_periodic", "array_tools/abc340_e"),
    ("DataStructure/RangeMap", "interval_count", "contest_array/abc380_e"),
    ("DataStructure/DynamicBitset", "shift_or", "contest_bits_lines/abc204_d"),
    ("DataStructure/ConvexHullTrick", "query_increasing", "contest_bits_lines/dp_z"),
    ("DataStructure/LiChaoTree", "add_segment", "contest_bits_lines/line_add_get_min",
     "contest_bits_lines/segment_add_get_min"),
    ("Graph/Graph", "shortest_path_dag", "contest_graph_io/abc375_g",
     "contest_graph_io/shortest_path"),
    ("Graph/Tree", "read_weighted_undirected", "contest_graph_io/abc070_d"),
    ("Others/FastIO", "writeln", "contest_graph_io/shortest_path"),
    ("Graph/EulerTourIndex", "HeavyFirst", "tree_features/vertex_set_path_composite"),
    ("Graph/HeavyLightLazy", "apply_path", "contest_hld_topk/GRL_5_E",
     "contest_hld_topk/vertex_set_path_composite"),
    ("DataStructure/TopkSumStructure", "range_freq", "contest_hld_topk/abc255_d"),
]

if __name__ == "__main__":
    with ThreadPoolExecutor(max_workers=4) as workers:
        for result in workers.map(check, PAGES):
            print(result)
