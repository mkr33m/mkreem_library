"""Check source revisions, usage examples, API names and Verify links."""
from check_contest_tools import check

for entry in (
    ("DataStructure/CompressedSegtree", "prod_by_id", "segtree_1d/point_set_range_composite"),
    ("DataStructure/DualSegtree", "DualSegtreeAction", "segtree_1d/range_affine_point_get", "segtree_1d/abc340_e"),
):
    print(check(entry))
