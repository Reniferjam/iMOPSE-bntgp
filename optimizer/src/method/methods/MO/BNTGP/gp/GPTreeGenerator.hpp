#pragma once

#include "GPTree.hpp"

#include <random>

namespace bntgp::gp
{
    // Depths are in edges (root = 0); GPTree::depth() counts levels.
    [[nodiscard]]
    GPTree generateRandomPairTree(
        std::mt19937& randomEngine,
        int maximumDepth
    );

    // minimumDepth > 0: ramped half-and-half with at least two distinct features;
    // otherwise the 2-argument generator.
    [[nodiscard]]
    GPTree generateRandomPairTree(
        std::mt19937& randomEngine,
        int minimumDepth,
        int maximumDepth
    );

    // CVRPTW initial tree: the root is an operator, each level continues with
    // probability 0.8, leaves are 50% constant / 50% feature.
    [[nodiscard]]
    GPTree generateCvrptwInitialTree(
        std::mt19937& randomEngine,
        int depthBudget
    );

    // Appends a small random subtree (about 3 nodes) and returns its root.
    [[nodiscard]]
    NodeIndex appendSmallRandomSubtree(
        std::mt19937& randomEngine,
        GPTree& destination
    );
}
