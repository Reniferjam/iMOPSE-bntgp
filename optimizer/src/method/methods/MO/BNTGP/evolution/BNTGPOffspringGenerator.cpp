#include "BNTGPOffspringGenerator.hpp"

#include "../archive/BNTGPArchive.hpp"
#include "../evaluation/BNTGPIndividualEvaluator.hpp"
#include "../evaluation/BNTGPTreeIdentity.hpp"
#include "../operators/selection/BNTGPGapSelection.hpp"
#include "BNTGPGenerationTrace.hpp"
#include "BNTGPVariation.hpp"

#include <cassert>
#include <cstddef>
#include <limits>
#include <utility>

namespace bntgp
{
    namespace
    {
        constexpr int MaximumVariationAttempts = 10;

        [[nodiscard]]
        BNTGPIndividualId takeNextIndividualId(
            BNTGPIndividualId& nextIndividualId) noexcept
        {
            assert(
                nextIndividualId !=
                std::numeric_limits<BNTGPIndividualId>::max()
            );

            const BNTGPIndividualId assignedId =
                nextIndividualId;

            ++nextIndividualId;

            return assignedId;
        }

        // Depth bounds are in edges; the defaults (0, INT_MAX) disable the gate.
        [[nodiscard]]
        bool isWithinDepthBounds(
            const BNTGPIndividual& individual,
            const int minimumDepth,
            const int maximumDepth)
        {
            if (minimumDepth <= 0 &&
                maximumDepth == std::numeric_limits<int>::max())
            {
                return true;
            }

            const int edges =
                static_cast<int>(individual.tree().depth()) - 1;

            return edges >= minimumDepth && edges <= maximumDepth;
        }

        void appendLineageRecord(
            BNTGPGenerationTrace* const generationTrace,
            const std::size_t generation,
            const std::size_t matingId,
            const std::size_t childSlot,
            const BNTGPIndividual& child,
            const BNTGPIndividual& firstParent,
            const BNTGPIndividual& secondParent,
            const BNTGPParentPair& parentPair,
            const BNTGPChildVariationTrace& childVariation,
            const bool crossoverSelected,
            const bool captureTreeSnapshots)
        {
            if (generationTrace == nullptr)
            {
                return;
            }

            BNTGPOffspringLineageRecord record{};

            record.generation = generation;
            record.matingId = matingId;
            record.childSlot = childSlot;

            record.childId = child.id();
            record.firstParentId = firstParent.id();
            record.secondParentId = secondParent.id();

            record.firstParentEvaluation =
                firstParent.evaluation();

            record.secondParentEvaluation =
                secondParent.evaluation();

            record.childEvaluation = child.evaluation();

            record.selectedObjective =
                parentPair.objective;

            record.firstParentGap =
                parentPair.firstGap;

            record.secondParentGap =
                parentPair.secondGap;

            record.crossoverSelected =
                crossoverSelected;

            record.parameterMutationSelected =
                childVariation.parameterMutationSelected;

            record.structuralMutation =
                childVariation.structuralMutation;

            record.treeIdentity =
                buildBNTGPEvaluationCacheKey(
                    child.tree()
                );

            record.treeNodeCount =
                child.tree().nodeCount();

            record.treeDepth =
                child.tree().depth();

            if (captureTreeSnapshots)
            {
                record.postCrossoverTree =
                    childVariation.postCrossoverTree;

                record.postParameterMutationTree =
                    childVariation.postParameterMutationTree;

                record.finalTree = child.tree();
            }

            generationTrace->offspring.push_back(
                std::move(record)
            );
        }
    }

    void generateBNTGPOffspring(
        std::vector<BNTGPIndividual>& offspring,
        BNTGPArchive& archive,
        const std::size_t targetPopulationSize,
        BNTGPGapSelection& parentSelection,
        BNTGPVariation& variation,
        BNTGPIndividualEvaluator& evaluator,
        std::mt19937& randomEngine,
        BNTGPIndividualId& nextIndividualId,
        const std::size_t generation,
        BNTGPGenerationTrace* const generationTrace,
        const bool captureTreeSnapshots,
        const int minTreeDepth,
        const int maxTreeDepth)
    {
        offspring.clear();

        offspring.reserve(
            targetPopulationSize
        );

        if (generationTrace != nullptr)
        {
            generationTrace->reset(
                generation,
                targetPopulationSize
            );
        }

        const std::vector<BNTGPParentPair>& parentPairs =
            parentSelection.select(
                archive,
                targetPopulationSize,
                randomEngine
            );

        const std::size_t archiveSize =
            archive.size();

        std::size_t matingId = 0U;

        for (const BNTGPParentPair& parentPair :
            parentPairs)
        {
            if (parentPair.firstIndex >= archiveSize ||
                parentPair.secondIndex >= archiveSize)
            {
                ++matingId;
                continue;
            }

            const BNTGPIndividual& firstParent =
                archive
                .entryAt(parentPair.firstIndex)
                .individual();

            const BNTGPIndividual& secondParent =
                archive
                .entryAt(parentPair.secondIndex)
                .individual();

            // Ids are assigned once per pair; retried variations reuse them.
            const BNTGPIndividualId firstChildId =
                takeNextIndividualId(nextIndividualId);

            const BNTGPIndividualId secondChildId =
                takeNextIndividualId(nextIndividualId);

            BNTGPIndividual firstChild = firstParent;
            BNTGPIndividual secondChild = secondParent;

            BNTGPVariationTrace variationTrace{};

            // Depth gate: retry variation until both children are within the depth bounds.
            for (int attempt = 0;
                attempt < MaximumVariationAttempts;
                ++attempt)
            {
                firstChild = firstParent;
                secondChild = secondParent;

                firstChild.setId(firstChildId);
                secondChild.setId(secondChildId);

                variationTrace = BNTGPVariationTrace{};

                variation.apply(
                    firstChild,
                    secondChild,
                    randomEngine,
                    generationTrace != nullptr
                    ? &variationTrace
                    : nullptr,
                    captureTreeSnapshots
                );

                if (isWithinDepthBounds(firstChild, minTreeDepth, maxTreeDepth) &&
                    isWithinDepthBounds(secondChild, minTreeDepth, maxTreeDepth))
                {
                    break;
                }
            }

            // Fallback: keep a copy of the parent (rejected as a duplicate by the cache / archive).
            if (!isWithinDepthBounds(firstChild, minTreeDepth, maxTreeDepth))
            {
                firstChild = firstParent;
                firstChild.setId(firstChildId);
            }

            if (!isWithinDepthBounds(secondChild, minTreeDepth, maxTreeDepth))
            {
                secondChild = secondParent;
                secondChild.setId(secondChildId);
            }

            evaluator.evaluate(
                firstChild
            );

            appendLineageRecord(
                generationTrace,
                generation,
                matingId,
                0U,
                firstChild,
                firstParent,
                secondParent,
                parentPair,
                variationTrace.firstChild,
                variationTrace.crossoverSelected,
                captureTreeSnapshots
            );

            offspring.push_back(
                std::move(firstChild)
            );

            if (offspring.size() <
                targetPopulationSize)
            {
                evaluator.evaluate(
                    secondChild
                );

                appendLineageRecord(
                    generationTrace,
                    generation,
                    matingId,
                    1U,
                    secondChild,
                    firstParent,
                    secondParent,
                    parentPair,
                    variationTrace.secondChild,
                    variationTrace.crossoverSelected,
                    captureTreeSnapshots
                );

                offspring.push_back(
                    std::move(secondChild)
                );
            }

            ++matingId;
        }

        assert(
            offspring.size() <=
            targetPopulationSize
        );

        if (generationTrace != nullptr)
        {
            assert(
                generationTrace->offspring.size() ==
                offspring.size()
            );
        }
    }
}
