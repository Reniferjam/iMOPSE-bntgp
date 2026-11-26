#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include "../gp/GPFeatureMask.hpp"
#include "../gp/GPSamplingSettings.hpp"

namespace bntgp
{
    // PER_NODE: every node is hit independently; PER_INDIVIDUAL: one random node per child.
    enum class StructuralMutationMode : std::uint8_t
    {
        PER_NODE,
        PER_INDIVIDUAL
    };

    // CVRPTW: the reference implementation's generator, depth budget = tree.maximumDepth.
    enum class InitialTreeGenerator : std::uint8_t
    {
        DEFAULT,
        CVRPTW
    };

    struct EvolutionParameters final
    {
        std::size_t populationSize{ 50U };
        std::size_t generationCount{ 2000U };
        int tournamentSize{ 2 };

        std::size_t progressInterval{ 50U };   // console output only, 0 = silent
    };

    struct VariationParameters final
    {
        double crossoverProbability{ 0.60 };
        double parameterMutationProbability{ 0.01 };
        double structuralMutationProbability{ 0.01 };

        StructuralMutationMode structuralMutationMode{
            StructuralMutationMode::PER_NODE };

        // true: replaced subtrees are tiny (~3 nodes); false: fresh trees up to maximumDepth.
        bool smallStructuralDonor{ false };

        int pruneDepth{ 0 };   // offspring are cut to this depth in edges, 0 = off
    };

    struct TreeParameters final
    {
        int maximumDepth{ 8 };
        bool softDepthEnabled{ true };
        int softDepthFreeEdges{ 9 };
        double softDepthMakespanPenalty{ 0.0 };
        double softDepthCostPenalty{ 0.0 };

        // Depths are in edges (root = 0).
        int initialMinimumDepth{ 0 };   // 0 = original random tree generator
        int minimumDepth{ 0 };          // offspring gate: smallest allowed depth, 0 = off
        int maximumOffspringDepth{      // offspring gate: largest allowed depth, max = off
            std::numeric_limits<int>::max() };

        InitialTreeGenerator initialGenerator{ InitialTreeGenerator::DEFAULT };
    };

    struct NodeStatisticsLoggerParameters final
    {
        bool enabled{ false };
        std::size_t samplingInterval{ 25U };
        bool useArchive{ false };
    };

    struct ParetoLineageLoggerParameters final
    {
        bool enabled{ false };

        std::size_t samplingInterval{ 1U };

        bool acceptedOnly{ false };

        bool logArchiveDeltas{ true };

        std::size_t streamBufferSizeBytes{ 1024U * 1024U };
    };

    struct ObjectiveStnLoggerParameters final
    {
        bool enabled{ false };

        std::size_t streamBufferSizeBytes{ 1024U * 1024U };
    };

    struct FullTreeTraceLoggerParameters final
    {
        bool enabled{ false };

        std::size_t streamBufferSizeBytes{ 8U * 1024U * 1024U };
    };

    struct LoggingParameters final
    {
        bool enabled{ true };

        NodeStatisticsLoggerParameters nodeStatistics{};
        ParetoLineageLoggerParameters paretoLineage{};
        ObjectiveStnLoggerParameters objectiveStn{};
        FullTreeTraceLoggerParameters fullTreeTrace{};
    };

    struct BNTGPParameters final
    {
        EvolutionParameters evolution{};
        VariationParameters variation{};
        TreeParameters tree{};
        gp::GPFeatureMask enabledFeatures{ gp::allGPFeatures() };
        gp::GPSamplingSettings sampling{};
        LoggingParameters logging{};

        std::optional<std::uint64_t> seedOverride{};
    };
}
