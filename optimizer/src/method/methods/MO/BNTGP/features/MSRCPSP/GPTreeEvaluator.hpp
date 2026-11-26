#pragma once

// MS-RCPSP tree evaluator. NOT shared with CVRPTW: it uses protected division
// (|denominator| < 1e-9 returns the numerator) and maps non-finite results to 0.

#include "FeatureValues.hpp"
#include "../../gp/GPTree.hpp"

namespace bntgp::gp
{
    [[nodiscard]]
    double evaluateTree(
        const GPTree& tree,
        const FeatureValuesView& featureValues
    ) noexcept;
}
