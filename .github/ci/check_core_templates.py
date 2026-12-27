"""Inspect pages, source revisions and links to the verification programs."""
from concurrent.futures import ThreadPoolExecutor

from check_contest_tools import check

PAGES = [
    ("Others/Monoid", "Affine", "sequence_features/queue_operate_all_composite"),
    ("DataStructure/Segtree", "ArgminSegtree", "monoid/practice2_j", "monoid/DSL_2_A"),
    ("DataStructure/NDArray", "Array3D", "ndarray/abc366_d", "ndarray/DPL_1_B"),
    ("Algorithm/TwoPointers", "max_right_all", "two_pointers/typical90_ah",
     "two_pointers/typical90_bx", "two_pointers/DSL_3_A"),
]

if __name__ == "__main__":
    with ThreadPoolExecutor(max_workers=4) as workers:
        for result in workers.map(check, PAGES):
            print(result)
