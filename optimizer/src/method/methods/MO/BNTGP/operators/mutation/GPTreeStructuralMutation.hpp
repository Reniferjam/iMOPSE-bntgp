#pragma once

#include "../../core/BNTGPIndividual.hpp"

#include <cstddef>
#include <random>

namespace bntgp::gp
{
    struct GPTreeStructuralMutationResult final
    {
        std::size_t selectedNodeCount{ 0U };
        std::size_t appliedReplacementCount{ 0U };
    };

    class GPTreeStructuralMutation final
    {
    public:
        // Per node: each node is replaced by a random tree up to maximumDepth
        // (or by a small subtree if smallDonor).
        [[nodiscard]]
        GPTreeStructuralMutationResult apply(
            BNTGPIndividual& individual,
            int maximumDepth,
            double nodeMutationProbability,
            std::mt19937& randomEngine,
            bool smallDonor = false
        );

        // Per individual: with the given probability one random node is replaced
        // by a small subtree.
        [[nodiscard]]
        GPTreeStructuralMutationResult applySingle(
            BNTGPIndividual& individual,
            double individualMutationProbability,
            std::mt19937& randomEngine
        );
    };
}