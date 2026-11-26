#include "CBNTGPCVRPTW.h"

#include "config/BNTGPConfigReader.hpp"
#include "evolution/BNTGPEvolutionEngine.hpp"

#include "decoding/CVRPTW/BNTGPCVRPTWDecoder.hpp"
#include "features/CVRPTW/CVRPTWFeatures.hpp"

#include "problem/problems/CVRPTW/CCVRPTW.h"

#include "utils/logger/CExperimentLogger.h"
#include "utils/random/CRandom.h"

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace
{
    [[nodiscard]]
    CCVRPTW& resolveCvrptwProblem(
        AProblem& problem)
    {
        auto* cvrptwProblem =
            dynamic_cast<CCVRPTW*>(&problem);

        if (cvrptwProblem == nullptr)
        {
            throw std::runtime_error(
                "BNTGP works only with the CVRPTW problem."
            );
        }

        if (cvrptwProblem->GetCVRPTWTemplate() == nullptr)
        {
            throw std::runtime_error(
                "BNTGP received null CVRPTW template."
            );
        }

        return *cvrptwProblem;
    }

    // Defaults of the Rust reference implementation (the shared BNTGPParameters{} are MS-RCPSP's).
    [[nodiscard]]
    bntgp::BNTGPParameters makeDefaultParameters()
    {
        using namespace bntgp;

        BNTGPParameters parameters{};

        parameters.evolution.populationSize = 50U;
        parameters.evolution.generationCount = 2000U;
        parameters.evolution.tournamentSize = 4;

        parameters.variation.crossoverProbability = 0.75;
        parameters.variation.parameterMutationProbability = 0.018;
        parameters.variation.structuralMutationProbability = 0.065;
        parameters.variation.structuralMutationMode =
            StructuralMutationMode::PER_INDIVIDUAL;
        parameters.variation.smallStructuralDonor = true;
        parameters.variation.pruneDepth = 8;

        // Depths are in edges; maximumDepth is the depth budget of the initial trees.
        parameters.tree.maximumDepth = 5;
        parameters.tree.initialMinimumDepth = 0;
        parameters.tree.minimumDepth = 0;
        parameters.tree.initialGenerator = InitialTreeGenerator::CVRPTW;

        // Penalty units: first objective = distance, second = delay.
        parameters.tree.softDepthEnabled = false;
        parameters.tree.softDepthMakespanPenalty = 0.1;
        parameters.tree.softDepthCostPenalty = 10.0;

        parameters.sampling.constantStyle = gp::ConstantStyle::CVRPTW;
        parameters.sampling.constantMinimum = -10.0;
        parameters.sampling.constantMaximum = 10.0;
        parameters.sampling.constantSigma = 0.5;
        parameters.sampling.pruneLeafFeatureProbability = 0.5;

        parameters.enabledFeatures =
            gp::allFeaturesMask(bntgp_cvrptw::features::catalog());

        return parameters;
    }

    [[nodiscard]]
    bntgp::BNTGPParameters readParameters(
        const SConfigMap* configuration)
    {
        if (configuration != nullptr)
        {
            return bntgp::ReadBNTGPConfiguration(
                *configuration,
                makeDefaultParameters()
            );
        }

        const SConfigMap emptyConfiguration{};

        return bntgp::ReadBNTGPConfiguration(
            emptyConfiguration,
            makeDefaultParameters()
        );
    }

    [[nodiscard]]
    std::uint64_t resolveSeed(
        const bntgp::BNTGPParameters& parameters)
    {
        if (parameters.seedOverride.has_value())
        {
            return *parameters.seedOverride;
        }

        return static_cast<std::uint64_t>(
            CRandom::GetSeed()
            );
    }

    // Output format: "distance;delay" per non-dominated solution.
    void logFinalArchive(
        const bntgp::BNTGPArchive& archive)
    {
        std::vector<
            const bntgp::BNTGPArchiveEntry*
        > sortedEntries;

        sortedEntries.reserve(
            archive.size()
        );

        for (const bntgp::BNTGPArchiveEntry& entry :
            archive.entries())
        {
            sortedEntries.push_back(
                &entry
            );
        }

        std::sort(
            sortedEntries.begin(),
            sortedEntries.end(),
            [](
                const bntgp::BNTGPArchiveEntry* first,
                const bntgp::BNTGPArchiveEntry* second)
            {
                const bntgp::BNTGPEvaluation&
                    firstEvaluation =
                    first->individual().evaluation();

                const bntgp::BNTGPEvaluation&
                    secondEvaluation =
                    second->individual().evaluation();

                if (firstEvaluation.makespan !=
                    secondEvaluation.makespan)
                {
                    return
                        firstEvaluation.makespan
                        <
                        secondEvaluation.makespan;
                }

                return
                    firstEvaluation.cost
                    <
                    secondEvaluation.cost;
            }
        );

        std::ostringstream resultStream;
        resultStream << std::setprecision(10);

        for (const bntgp::BNTGPArchiveEntry* entry :
            sortedEntries)
        {
            const auto& current = entry->individual().evaluation();
            bool isDominated = false;
            for (const auto* otherEntry : sortedEntries)
            {
                if (otherEntry == entry)
                {
                    continue;
                }

                const auto& other = otherEntry->individual().evaluation();
                if (other.makespan <= current.makespan && other.cost <= current.cost &&
                    (other.makespan < current.makespan || other.cost < current.cost))
                {
                    isDominated = true;
                    break;
                }
            }

            if (isDominated)
            {
                continue;
            }

            resultStream
                << current.makespan
                << ';'
                << current.cost
                << '\n';
        }

        CExperimentLogger::LogResult(
            resultStream.str().c_str()
        );
    }
}

CBNTGPCVRPTW::CBNTGPCVRPTW(
    AProblem* problem,
    SConfigMap* const configuration)
    : problem_(problem),
    configuration_(configuration)
{
}

void CBNTGPCVRPTW::RunOptimization()
{
    // The feature catalog must be selected before the configuration is read.
    bntgp::gp::setActiveFeatureCatalog(
        bntgp_cvrptw::features::catalog()
    );

    CCVRPTW& cvrptw =
        resolveCvrptwProblem(
            *problem_
        );

    bntgp::BNTGPParameters parameters =
        readParameters(
            configuration_
        );

    const std::uint64_t runSeed =
        resolveSeed(parameters);

    auto decoder = std::make_unique<
        bntgp_cvrptw::decoding::cvrptw::BNTGPCVRPTWDecoder
    >(
        cvrptw,
        parameters.tree
    );

    bntgp::BNTGPEvolutionEngine engine{
        std::move(decoder),
        std::move(parameters),
        runSeed
    };

    engine.run();

    logFinalArchive(
        engine.archive()
    );
}
