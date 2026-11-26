#include "BNTGPNodeStatisticsLogger.hpp"

#include "../gp/FeatureCatalogRuntime.hpp"

#include "utils/logger/CExperimentLogger.h"

#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>

namespace bntgp
{
    namespace
    {
        // Column names come from the active problem's feature catalog, in sampling order.

        struct NodeDistributionSnapshot final
        {
            std::size_t poolSize{ 0U };
            std::size_t totalNodeCount{ 0U };

            std::array<
                std::size_t,
                gp::MaxFeatureCount
            > featureCounts{};
        };

        void accumulateTreeStatistics(
            const gp::GPTree& tree,
            NodeDistributionSnapshot& snapshot) noexcept
        {
            snapshot.totalNodeCount +=
                tree.nodeCount();

            for (const gp::GPNode& node :
                tree.nodes())
            {
                if (node.kind !=
                    gp::NodeKind::FEATURE)
                {
                    continue;
                }

                const std::size_t featureIndex =
                    static_cast<std::size_t>(
                        node.feature
                    );

                if (featureIndex >= gp::MaxFeatureCount)
                {
                    continue;
                }

                ++snapshot
                    .featureCounts[featureIndex];
            }
        }

        [[nodiscard]]
        NodeDistributionSnapshot
            collectPopulationStatistics(
                const std::vector<BNTGPIndividual>& population)
        {
            NodeDistributionSnapshot snapshot{};
            snapshot.poolSize = population.size();

            for (const BNTGPIndividual& individual :
                population)
            {
                accumulateTreeStatistics(
                    individual.tree(),
                    snapshot
                );
            }

            return snapshot;
        }

        [[nodiscard]]
        NodeDistributionSnapshot
            collectArchiveStatistics(
                const BNTGPArchive& archive)
        {
            NodeDistributionSnapshot snapshot{};
            snapshot.poolSize = archive.size();

            for (const BNTGPArchiveEntry& entry :
                archive.entries())
            {
                accumulateTreeStatistics(
                    entry.individual().tree(),
                    snapshot
                );
            }

            return snapshot;
        }

        void writeSnapshotToFile(
            const NodeDistributionSnapshot& snapshot,
            const std::size_t generation,
            const char* const sourceName,
            const bool overwrite)
        {
            if (CExperimentLogger::
                m_OutputDataPathPrefix.empty())
            {
                return;
            }

            const std::filesystem::path outputPath =
                std::filesystem::path(
                    CExperimentLogger::
                    m_OutputDataPathPrefix
                )
                /
                (
                    "node_distribution_"
                    +
                    std::string(sourceName)
                    +
                    ".csv"
                    );

            std::ofstream output(
                outputPath,
                overwrite
                ? std::ios::out
                : (
                    std::ios::out
                    |
                    std::ios::app
                    )
            );

            if (!output.is_open())
            {
                return;
            }

            if (overwrite)
            {
                output
                    << "generation,pool_size,total_nodes";

                const gp::RuntimeFeatureCatalog& catalog =
                    gp::activeFeatureCatalog();

                for (std::size_t position = 0U;
                    position < catalog.count;
                    ++position)
                {
                    output
                        << ","
                        << catalog.shortNames[
                            catalog.samplingOrder[position]
                        ];
                }

                output << "\n";
            }

            output
                << generation
                << ","
                << snapshot.poolSize
                << ","
                << snapshot.totalNodeCount;

            const gp::RuntimeFeatureCatalog& catalog =
                gp::activeFeatureCatalog();

            for (std::size_t position = 0U;
                position < catalog.count;
                ++position)
            {
                output
                    << ","
                    << snapshot.featureCounts[
                        catalog.samplingOrder[position]
                    ];
            }

            output << "\n";
        }
    }

    BNTGPNodeStatisticsLogger::
        BNTGPNodeStatisticsLogger(
            NodeStatisticsLoggerParameters parameters) noexcept
        : parameters_(std::move(parameters))
    {
    }

    BNTGPLogEventMask
        BNTGPNodeStatisticsLogger::subscribedEvents()
            const noexcept
    {
        return
            BNTGPLogEvent::RunStarted |
            BNTGPLogEvent::GenerationCompleted;
    }

    void BNTGPNodeStatisticsLogger::onRunStarted(
        const BNTGPLoggingContext& context)
    {
        writeSnapshot(
            0U,
            true,
            context.population,
            context.archive
        );
    }

    void BNTGPNodeStatisticsLogger::onGenerationCompleted(
        const BNTGPLoggingContext& context)
    {
        const bool reachedSamplingStep =
            parameters_.samplingInterval > 0U
            &&
            (
                context.generation %
                parameters_.samplingInterval
                ) == 0U;

        const bool isFinalConfiguredGeneration =
            context.generation ==
            context.configuredGenerationCount;

        if (!reachedSamplingStep &&
            !isFinalConfiguredGeneration)
        {
            return;
        }

        writeSnapshot(
            context.generation,
            false,
            context.population,
            context.archive
        );
    }

    void BNTGPNodeStatisticsLogger::writeSnapshot(
        const std::size_t generation,
        const bool overwrite,
        const std::vector<BNTGPIndividual>& population,
        const BNTGPArchive& archive) const
    {
        if (parameters_.useArchive)
        {
            const NodeDistributionSnapshot snapshot =
                collectArchiveStatistics(
                    archive
                );

            writeSnapshotToFile(
                snapshot,
                generation,
                "archive",
                overwrite
            );

            return;
        }

        const NodeDistributionSnapshot snapshot =
            collectPopulationStatistics(
                population
            );

        writeSnapshotToFile(
            snapshot,
            generation,
            "population",
            overwrite
        );
    }
}
