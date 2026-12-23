#ifndef FunctionalGraphGroup_HPP
#define FunctionalGraphGroup_HPP

#include "FunctionalGraphMonoid.hpp"

// inv(a) is a two-sided inverse; no commutativity is required.
// Only one prefix product per vertex is stored in addition to the graph.
template<class S, auto op, auto e, auto inv>
class FunctionalGraphGroup : public functional_graph_detail::Products<S, op, e, inv> {
public:
    using functional_graph_detail::Products<S, op, e, inv>::Products;
};

#endif // FunctionalGraphGroup_HPP
