#include "GPTreeGenerator.hpp"

#include "GPFeatureMask.hpp"
#include "GPSamplingSettings.hpp"

#include <algorithm>
#include <cassert>
#include <array>
#include <cstddef>
#include <random>
#include <vector>

namespace bntgp::gp
{
    namespace
    {
        constexpr double LeafProbability = 0.25;
        constexpr double FeatureTerminalProbability = 0.70;

        constexpr double MinimumConstantValue = -1.0;
        constexpr double MaximumConstantValue = 1.0;

        constexpr std::size_t MaximumInitialReserve = 127U;

        // Gives up requiring >= 2 distinct features after this many attempts.
        constexpr int MaximumBoundedAttempts = 100;

        inline constexpr std::array<BinaryOp, 6U>
            BinaryOperationSamplingOrder{
                BinaryOp::ADD,
                BinaryOp::SUB,
                BinaryOp::MUL,
                BinaryOp::DIV,
                BinaryOp::MIN,
                BinaryOp::MAX
        };

        [[nodiscard]]
        std::size_t calculateReserveHint(
            const int maximumDepth
        ) noexcept
        {
            std::size_t totalNodeCount = 1U;
            std::size_t nodesOnLevel = 1U;

            for (int level = 0;
                level < maximumDepth &&
                totalNodeCount < MaximumInitialReserve;
                ++level)
            {
                nodesOnLevel *= 2U;

                totalNodeCount = std::min(
                    MaximumInitialReserve,
                    totalNodeCount + nodesOnLevel
                );
            }

            return totalNodeCount;
        }

        [[nodiscard]]
        BinaryOp sampleBinaryOperation(
            std::mt19937& randomEngine)
        {
            std::uniform_int_distribution<int> distribution(
                0,
                static_cast<int>(
                    BinaryOperationSamplingOrder.size()
                    ) - 1
            );

            return BinaryOperationSamplingOrder[
                static_cast<std::size_t>(
                    distribution(randomEngine)
                    )
            ];
        }

        [[nodiscard]]
        FeatureIndex sampleFeature(std::mt19937& randomEngine)
        {
            return sampleActiveGPFeature(randomEngine);
        }

        // DEFAULT style keeps the original single uniform draw (same RNG stream).
        [[nodiscard]]
        double sampleConstantLeaf(std::mt19937& randomEngine)
        {
            if (activeGPSampling().constantStyle == ConstantStyle::CVRPTW)
            {
                return sampleCvrptwNewConstant(randomEngine);
            }

            std::uniform_real_distribution<double>
                unitDistribution(0.0, 1.0);

            const double unitValue =
                unitDistribution(randomEngine);

            return MinimumConstantValue +
                unitValue *
                (MaximumConstantValue - MinimumConstantValue);
        }

        [[nodiscard]]
        NodeIndex growPairTree(
            std::mt19937& randomEngine,
            GPTree& tree,
            const int currentDepth,
            const int maximumDepth)
        {
            std::uniform_real_distribution<double>
                unitDistribution(0.0, 1.0);

            if (currentDepth == maximumDepth ||
                unitDistribution(randomEngine) < LeafProbability)
            {
                GPNode terminalNode{};

                if (unitDistribution(randomEngine) <
                    FeatureTerminalProbability)
                {
                    terminalNode.kind = NodeKind::FEATURE;
                    terminalNode.feature =
                        sampleFeature(randomEngine);
                }
                else
                {
                    terminalNode.kind = NodeKind::CONST;

                    terminalNode.constant =
                        sampleConstantLeaf(randomEngine);
                }

                return tree.appendNode(terminalNode);
            }

            GPNode operationNode{};
            operationNode.kind = NodeKind::BINARY;
            operationNode.binaryOperation =
                sampleBinaryOperation(randomEngine);

            operationNode.left = growPairTree(
                randomEngine,
                tree,
                currentDepth + 1,
                maximumDepth
            );

            operationNode.right = growPairTree(
                randomEngine,
                tree,
                currentDepth + 1,
                maximumDepth
            );

            return tree.appendNode(operationNode);
        }

        // Leaf forbidden above minimumDepth, forced at targetDepth; `full` = no random leaves before that.
        [[nodiscard]]
        NodeIndex growBoundedTree(
            std::mt19937& randomEngine,
            GPTree& tree,
            const int currentDepth,
            const int minimumDepth,
            const int targetDepth,
            const bool full)
        {
            std::uniform_real_distribution<double>
                unitDistribution(0.0, 1.0);

            const bool forcedLeaf = currentDepth >= targetDepth;
            const bool leafAllowed = currentDepth >= minimumDepth;

            if (forcedLeaf ||
                (leafAllowed && !full &&
                    unitDistribution(randomEngine) < LeafProbability))
            {
                GPNode terminalNode{};

                if (unitDistribution(randomEngine) <
                    FeatureTerminalProbability)
                {
                    terminalNode.kind = NodeKind::FEATURE;
                    terminalNode.feature = sampleFeature(randomEngine);
                }
                else
                {
                    terminalNode.kind = NodeKind::CONST;
                    terminalNode.constant =
                        sampleConstantLeaf(randomEngine);
                }

                return tree.appendNode(terminalNode);
            }

            GPNode operationNode{};
            operationNode.kind = NodeKind::BINARY;
            operationNode.binaryOperation =
                sampleBinaryOperation(randomEngine);

            operationNode.left = growBoundedTree(
                randomEngine, tree, currentDepth + 1,
                minimumDepth, targetDepth, full);

            operationNode.right = growBoundedTree(
                randomEngine, tree, currentDepth + 1,
                minimumDepth, targetDepth, full);

            return tree.appendNode(operationNode);
        }

        [[nodiscard]]
        std::size_t countDistinctFeatures(const GPTree& tree)
        {
            std::vector<FeatureIndex> seen;

            for (const GPNode& node : tree.nodes())
            {
                if (node.kind == NodeKind::FEATURE &&
                    std::find(seen.begin(), seen.end(), node.feature) ==
                    seen.end())
                {
                    seen.push_back(node.feature);
                }
            }

            return seen.size();
        }
    }

    GPTree generateRandomPairTree(
        std::mt19937& randomEngine,
        const int maximumDepth)
    {
        assert(maximumDepth >= 0);

        GPTree tree;
        tree.reserve(
            calculateReserveHint(maximumDepth)
        );

        do
        {
            tree.clear();

            const NodeIndex rootIndex = growPairTree(
                randomEngine,
                tree,
                0,
                maximumDepth
            );

            tree.setRoot(rootIndex);
        } while (!tree.hasAnyFeature());

        return tree;
    }

    GPTree generateRandomPairTree(
        std::mt19937& randomEngine,
        const int minimumDepth,
        const int maximumDepth)
    {
        if (minimumDepth <= 0)
        {
            return generateRandomPairTree(randomEngine, maximumDepth);
        }

        assert(maximumDepth >= minimumDepth);

        GPTree tree;
        tree.reserve(calculateReserveHint(maximumDepth));

        std::uniform_int_distribution<int> depthDistribution(
            minimumDepth, maximumDepth);
        std::bernoulli_distribution fullDistribution(0.5);

        for (int attempt = 0; ; ++attempt)
        {
            tree.clear();

            const int targetDepth = depthDistribution(randomEngine);
            const bool full = fullDistribution(randomEngine);

            tree.setRoot(growBoundedTree(
                randomEngine, tree, 0, minimumDepth, targetDepth, full));

            if (!tree.hasAnyFeature())
            {
                continue;
            }

            if (countDistinctFeatures(tree) >= 2U ||
                attempt >= MaximumBoundedAttempts)
            {
                return tree;
            }
        }
    }

    namespace
    {
        [[nodiscard]]
        NodeIndex appendCvrptwLeaf(
            std::mt19937& randomEngine,
            GPTree& tree)
        {
            GPNode leaf{};

            if (std::bernoulli_distribution(0.5)(randomEngine))
            {
                leaf.kind = NodeKind::CONST;
                leaf.constant = sampleConstantLeaf(randomEngine);
            }
            else
            {
                leaf.kind = NodeKind::FEATURE;
                leaf.feature = sampleFeature(randomEngine);
            }

            return tree.appendNode(leaf);
        }

        // remainingDepth counts down from the depth budget to 0 (leaf level).
        [[nodiscard]]
        NodeIndex growCvrptwTree(
            std::mt19937& randomEngine,
            GPTree& tree,
            const int remainingDepth,
            const int depthBudget)
        {
            constexpr double ContinuationProbability = 0.8;

            const bool isRoot = remainingDepth == depthBudget;

            if (remainingDepth <= 0 ||
                (!isRoot &&
                    !std::bernoulli_distribution(
                        ContinuationProbability)(randomEngine)))
            {
                return appendCvrptwLeaf(randomEngine, tree);
            }

            GPNode operationNode{};
            operationNode.kind = NodeKind::BINARY;
            operationNode.binaryOperation =
                sampleBinaryOperation(randomEngine);

            operationNode.left = growCvrptwTree(
                randomEngine, tree, remainingDepth - 1, depthBudget);

            operationNode.right = growCvrptwTree(
                randomEngine, tree, remainingDepth - 1, depthBudget);

            return tree.appendNode(operationNode);
        }
    }

    GPTree generateCvrptwInitialTree(
        std::mt19937& randomEngine,
        const int depthBudget)
    {
        assert(depthBudget >= 1);

        GPTree tree;
        tree.reserve(calculateReserveHint(depthBudget));

        do
        {
            tree.clear();

            tree.setRoot(growCvrptwTree(
                randomEngine, tree, depthBudget, depthBudget));
        } while (!tree.hasAnyFeature());

        return tree;
    }

    NodeIndex appendSmallRandomSubtree(
        std::mt19937& randomEngine,
        GPTree& destination)
    {
        std::uniform_int_distribution<int> kindDistribution(0, 2);

        switch (kindDistribution(randomEngine))
        {
        case 0:
        {
            GPNode leaf{};
            leaf.kind = NodeKind::CONST;
            leaf.constant = sampleConstantLeaf(randomEngine);
            return destination.appendNode(leaf);
        }

        case 1:
        {
            GPNode operationNode{};
            operationNode.kind = NodeKind::BINARY;
            operationNode.binaryOperation =
                sampleBinaryOperation(randomEngine);

            operationNode.left =
                appendSmallRandomSubtree(randomEngine, destination);

            operationNode.right =
                appendSmallRandomSubtree(randomEngine, destination);

            return destination.appendNode(operationNode);
        }

        default:
        {
            GPNode leaf{};
            leaf.kind = NodeKind::FEATURE;
            leaf.feature = sampleFeature(randomEngine);
            return destination.appendNode(leaf);
        }
        }
    }
}
