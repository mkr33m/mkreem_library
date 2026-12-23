#include "../default_includes.hpp"
#include "../DataStructure/UnionFind.hpp"
#include "../String/RollingHash.hpp"
#include "../Math/Matrix.hpp"
#include "../Others/Ops.hpp"
#include "../Algorithm/Doubling.hpp"
#include "../String/RollingHash.hpp"

int main() {
    UnionFind uf(2);
    uf.merge(0, 1);
    assert(uf.same(0, 1));
    RollingHash hash("abcabc");
    assert(hash.get(0, 3) == hash.get(3, 6));
    Matrix<AddMulOps<int>> mat{{1, 2}, {3, 4}};
    assert((mat * mat)[0][0] == 7);
    Doubling<> doubling({1, 0}, 4);
    assert(doubling.to(0, 3) == 1);
}
