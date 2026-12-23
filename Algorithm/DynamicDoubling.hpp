#ifndef DynamicDoubling_HPP
#define DynamicDoubling_HPP

#include "../Graph/DynamicFunctionalGraph.hpp"

// The same dynamic forest serves both the jumping and graph-query interfaces.
// In particular, an update never invalidates a dense table that must be rebuilt.
template<class S = void, auto op = nullptr, auto e = nullptr>
struct DynamicDoubling : DynamicFunctionalGraph<S, op, e> {
    using DynamicFunctionalGraph<S, op, e>::DynamicFunctionalGraph;
};

DynamicDoubling(const std::vector<int>&) -> DynamicDoubling<>;

#endif // DynamicDoubling_HPP
