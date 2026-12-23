#include "../Others/Debug.hpp"
#include "../default_includes.hpp"

#ifdef LOCAL
#error This test must run without LOCAL.
#endif

struct Point {
    int x, y;
    DEBUG_FIELDS(x, y)
};

int main() {
    int calls = 0;
    Initialize_DebugOutput();
    if (debug::set_file("unexpected-debug-output.txt")) return 1;
    Point p{1, 2};

    // 提出時は LOCAL 内だけにある名前も参照しない。
    debug();
    debug(++calls, local_only);
    debug_if(++calls, ++calls);
    debug_first(++calls, local_only);
    debug_slice(local_only, ++calls, 5);
    debug_grid(++calls);
    debug_grid(local_only, ++calls, 5, 0, 3);
    debug_bits(++calls, 8);
    debug_diff(local_only, ++calls);
    debug_diff_first(local_only, ++calls);
    debug_assert(++calls);
    debug_assert_eq(++calls, local_only);
    debug_assert_eq(local_only, 1, ++calls);

    if (p.x == 1)
        debug(++calls);
    else
        return 1;
    return calls != 0 || p.y != 2;
}
