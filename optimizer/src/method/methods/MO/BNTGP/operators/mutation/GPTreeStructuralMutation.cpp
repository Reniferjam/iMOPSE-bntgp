#include "GPTreeStructuralMutation.hpp"

#include "../../gp/GPTreeGenerator.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <random>
#include <vector>

namespace bntgp::gp
{
    namespace
    {
        constexpr std::size_t MaximumAcceptedNodeCount =
            100000U;

        [[nodiscard]]
        NodeIndex copySubtree(
            const GPTree& source,
            const NodeIndex sourceIndex,
            GPTree& destination)
        {
            assert(source.contains(sourceIndex));

            GPNode copiedNode =
                source.node(sourceIndex);

            switch (copiedNode.kind)
            {
            case NodeKind::CONST:
            case NodeKind::FEATURE:
            {
                copiedNode.left =
                    InvalidNodeIndex;

                copiedNode.right =
                    InvalidNodeIndex;

                break;
            }

            case NodeKind::UNARY:
            {
                copiedNode.left =
                    copySubtree(
                        source,
                        copiedNode.left,
                        destination
                    );

                copiedNode.right =
                    InvalidNodeIndex;

                break;
            }

            case NodeKind::BINARY:
            {
                copiedNode.left =
                    copySubtree(
                        source,
                        copiedNode.left,
                        destination
                    );

                copiedNode.right =
                    copySubtree(
                        source,
                        copiedNode.right,
                        destination
                    );

                break;
            }
            }

            return destination.appendNode(
                copiedNode
            );
        }

        [[nodiscard]]
        NodeIndex rebuildWithMutations(
            const GPTree& originalTree,
            const NodeIndex originalIndex,
            const int currentDepth,
            const int maximumDepth,
            const std::vector<unsigned char>& selectedNodes,
            GPTree& mutatedTree,
            std::mt19937& randomEngine,
            std::size_t& appliedReplacementCount,
            const bool smallDonor)
        {
            assert(
                originalTree.contains(
                    originalIndex
                )
            );

            const auto position =
                static_cast<std::size_t>(
                    originalIndex
                );

            assert(
                position <
                selectedNodes.size()
            );

            if (selectedNodes[position] != 0U && smallDonor)
            {
                ++appliedReplacementCount;

                return appendSmallRandomSubtree(
                    randomEngine,
                    mutatedTree
                );
            }

            if (selectedNodes[position] != 0U)
            {

                const int availableSubtreeDepth = maximumDepth;

                GPTree donorTree =
                    generateRandomPairTree(
                        randomEngine,
                        availableSubtreeDepth
                    );

                ++appliedReplacementCount;

                return copySubtree(
                    donorTree,
                    donorTree.rootIndex(),
                    mutatedTree
                );
            }

            GPNode copiedNode =
                originalTree.node(
                    originalIndex
                );

            switch (copiedNode.kind)
            {
            case NodeKind::CONST:
            case NodeKind::FEATURE:
            {
                copiedNode.left =
                    InvalidNodeIndex;

                copiedNode.right =
                    InvalidNodeIndex;

                break;
            }

            case NodeKind::UNARY:
            {
                copiedNode.left =
                    rebuildWithMutations(
                        originalTree,
                        copiedNode.left,
                        currentDepth + 1,
                        maximumDepth,
                        selectedNodes,
                        mutatedTree,
                        randomEngine,
                        appliedReplacementCount,
                        smallDonor
                    );

                copiedNode.right =
                    InvalidNodeIndex;

                break;
            }

            case NodeKind::BINARY:
            {
                copiedNode.left =
                    rebuildWithMutations(
                        originalTree,
                        copiedNode.left,
                        currentDepth + 1,
                        maximumDepth,
                        selectedNodes,
                        mutatedTree,
                        randomEngine,
                        appliedReplacementCount,
                        smallDonor
                    );

                copiedNode.right =
                    rebuildWithMutations(
                        originalTree,
                        copiedNode.right,
                        currentDepth + 1,
                        maximumDepth,
                        selectedNodes,
                        mutatedTree,
                        randomEngine,
                        appliedReplacementCount,
                        smallDonor
                    );

                break;
            }
            }

            return mutatedTree.appendNode(
                copiedNode
            );
        }

        [[nodiscard]]
        bool isAcceptableResult(
            const GPTree& tree)
        {
            if (
                tree.isEmpty()
                ||
                !tree.isStructurallySound()
                ||
                !tree.hasAnyFeature()
                ||
                tree.nodeCount() >
                    MaximumAcceptedNodeCount || tree.depth() > 256U
            )
            {
                return false;
            }

            return true;
        }
    }

    GPTreeStructuralMutationResult
        GPTreeStructuralMutation::apply(
            BNTGPIndividual& individual,
            const int maximumDepth,
            const double nodeMutationProbability,
            std::mt19937& randomEngine,
            const bool smallDonor)
    {
        assert(maximumDepth >= 0);

        assert(
            nodeMutationProbability >= 0.0
            &&
            nodeMutationProbability <= 1.0
        );

        GPTreeStructuralMutationResult result{};

        const GPTree& originalTree =
            individual.tree();

        if (
            originalTree.isEmpty()
            ||
            nodeMutationProbability <= 0.0
        )
        {
            return result;
        }

        assert(
            originalTree.isStructurallySound()
        );

        const std::size_t originalNodeCount =
            originalTree.nodeCount();

        std::vector<unsigned char> selectedNodes(
            originalNodeCount,
            0U
        );

        std::bernoulli_distribution shouldMutate(
            nodeMutationProbability
        );

        for (
            std::size_t nodeIndex = 0U;
            nodeIndex < originalNodeCount;
            ++nodeIndex
        )
        {
            if (shouldMutate(randomEngine))
            {
                selectedNodes[nodeIndex] = 1U;

                ++result.selectedNodeCount;
            }
        }

        if (result.selectedNodeCount == 0U)
        {
            return result;
        }

        GPTree mutatedTree;

        mutatedTree.reserve(
            originalNodeCount
        );

        std::size_t appliedReplacementCount =
            0U;

        const NodeIndex mutatedRoot =
            rebuildWithMutations(
                originalTree,
                originalTree.rootIndex(),
                0,
                maximumDepth,
                selectedNodes,
                mutatedTree,
                randomEngine,
                appliedReplacementCount,
                smallDonor
            );

        mutatedTree.setRoot(
            mutatedRoot
        );

        if (
            !isAcceptableResult(
                mutatedTree
            )
        )
        {
            result.appliedReplacementCount = 0U;

            return result;
        }

        GPTree& destinationTree =
            individual.treeForModification();

        destinationTree =
            std::move(mutatedTree);

        result.appliedReplacementCount =
            appliedReplacementCount;

        return result;
    }

    GPTreeStructuralMutationResult
        GPTreeStructuralMutation::applySingle(
            BNTGPIndividual& individual,
            const double individualMutationProbability,
            std::mt19937& randomEngine)
    {
        assert(
            individualMutationProbability >= 0.0
            &&
            individualMutationProbability <= 1.0
        );

        GPTreeStructuralMutationResult result{};

        const GPTree& originalTree =
            individual.tree();

        if (
            originalTree.isEmpty()
            ||
            individualMutationProbability <= 0.0
        )
        {
            return result;
        }

        std::bernoulli_distribution shouldMutate(
            individualMutationProbability
        );

        if (!shouldMutate(randomEngine))
        {
            return result;
        }

        assert(
            originalTree.isStructurallySound()
        );

        // Uniform choice among the nodes that are part of the tree.
        std::vector<NodeIndex> reachableNodes;
        reachableNodes.reserve(
            originalTree.nodeCount()
        );

        std::vector<NodeIndex> pending;
        pending.push_back(
            originalTree.rootIndex()
        );

        while (!pending.empty())
        {
            const NodeIndex index = pending.back();
            pending.pop_back();

            reachableNodes.push_back(index);

            const GPNode& node =
                originalTree.node(index);

            if (node.kind == NodeKind::UNARY)
            {
                pending.push_back(node.left);
            }
            else if (node.kind == NodeKind::BINARY)
            {
                pending.push_back(node.left);
                pending.push_back(node.right);
            }
        }

        std::uniform_int_distribution<std::size_t> pick(
            0U,
            reachableNodes.size() - 1U
        );

        std::vector<unsigned char> selectedNodes(
            originalTree.nodeCount(),
            0U
        );

        selectedNodes[
            static_cast<std::size_t>(
                reachableNodes[pick(randomEngine)]
            )
        ] = 1U;

        result.selectedNodeCount = 1U;

        GPTree mutatedTree;

        mutatedTree.reserve(
            originalTree.nodeCount()
        );

        std::size_t appliedReplacementCount =
            0U;

        const NodeIndex mutatedRoot =
            rebuildWithMutations(
                originalTree,
                originalTree.rootIndex(),
                0,
                0,
                selectedNodes,
                mutatedTree,
                randomEngine,
                appliedReplacementCount,
                true
            );

        mutatedTree.setRoot(
            mutatedRoot
        );

        if (
            !isAcceptableResult(
                mutatedTree
            )
        )
        {
            return result;
        }

        individual.treeForModification() =
            std::move(mutatedTree);

        result.appliedReplacementCount =
            appliedReplacementCount;

        return result;
    }
}