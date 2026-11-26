#include "BNTGPConfigReader.hpp"

#include "method/configMap/SConfigMap.h"

#include <cmath>
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace bntgp
{
    namespace
    {
        [[nodiscard]]
        int ReadInt(
            SConfigMap& config,
            const char* key,
            const int defaultValue)
        {
            int value = defaultValue;
            config.TakeValue(key, value);
            return value;
        }

        [[nodiscard]]
        double ReadDouble(
            SConfigMap& config,
            const char* key,
            const double defaultValue)
        {
            double value = defaultValue;
            config.TakeValue(key, value);
            return value;
        }

        [[nodiscard]]
        bool ReadBoolean(
            SConfigMap& config,
            const char* key,
            const bool defaultValue)
        {
            const int numericDefault = defaultValue ? 1 : 0;
            const int value = ReadInt(config, key, numericDefault);

            return value != 0;
        }

        void ValidatePopulationSize(const int value)
        {
            if (value <= 0)
            {
                throw std::invalid_argument(
                    "BNTGP configuration: PopulationSize must be greater "
                    "than zero.");
            }
        }

        void ValidateGenerationCount(const int value)
        {
            if (value < 0)
            {
                throw std::invalid_argument(
                    "BNTGP configuration: Generations cannot be negative.");
            }
        }

        void ValidateTournamentSize(const int value)
        {
            if (value <= 0)
            {
                throw std::invalid_argument(
                    "BNTGP configuration: TournamentSize must be greater "
                    "than zero.");
            }
        }

        void ValidateMaximumTreeDepth(const int value)
        {
            if (value <= 0)
            {
                throw std::invalid_argument(
                    "BNTGP configuration: MaxDepth must be greater "
                    "than zero.");
            }
        }

        void ValidateSamplingInterval(const int value)
        {
            if (value < 0)
            {
                throw std::invalid_argument(
                    "BNTGP configuration: NodeStatsEvery cannot be negative.");
            }
        }

        void ValidatePositiveSamplingInterval(
            const int value,
            const char* parameterName)
        {
            if (value <= 0)
            {
                throw std::invalid_argument(
                    std::string("BNTGP configuration: ") +
                    parameterName +
                    " must be greater than zero.");
            }
        }

        void ValidateBufferSizeKilobytes(const int value)
        {
            if (value <= 0)
            {
                throw std::invalid_argument(
                    "BNTGP configuration: ParetoLineageBufferKB must be "
                    "greater than zero.");
            }
        }

        void ValidateProbability(
            const double value,
            const char* parameterName)
        {
            if (!std::isfinite(value) || value < 0.0 || value > 1.0)
            {
                throw std::invalid_argument(
                    std::string("BNTGP configuration: ") +
                    parameterName +
                    " must be a finite value in the range [0, 1].");
            }
        }

        // Reads a word-valued key and upper-cases it. false = key absent.
        [[nodiscard]]
        bool ReadUpperString(
            SConfigMap& config,
            const char* key,
            std::string& value)
        {
            if (!config.TakeValue(key, value))
            {
                return false;
            }

            std::transform(
                value.begin(),
                value.end(),
                value.begin(),
                [](unsigned char ch)
                {
                    return static_cast<char>(std::toupper(ch));
                });

            return true;
        }

        [[noreturn]]
        void ThrowBadChoice(
            const char* key,
            const char* choices)
        {
            throw std::invalid_argument(
                std::string("BNTGP configuration: ") +
                key +
                " must be one of: " +
                choices +
                ".");
        }
    }

    BNTGPParameters ReadBNTGPConfiguration(
        const SConfigMap& sourceConfig)
    {
        return ReadBNTGPConfiguration(
            sourceConfig,
            BNTGPParameters{});
    }

    // `defaults` are per problem; the active feature catalog must be set first.
    BNTGPParameters ReadBNTGPConfiguration(
        const SConfigMap& sourceConfig,
        const BNTGPParameters& defaults)
    {
        SConfigMap config = sourceConfig;

        BNTGPParameters parameters = defaults;

        const int populationSize = ReadInt(
            config,
            "PopulationSize",
            static_cast<int>(parameters.evolution.populationSize));

        const int generationCount = ReadInt(
            config,
            "Generations",
            static_cast<int>(parameters.evolution.generationCount));

        const int tournamentSize = ReadInt(
            config,
            "TournamentSize",
            parameters.evolution.tournamentSize);

        ValidatePopulationSize(populationSize);
        ValidateGenerationCount(generationCount);
        ValidateTournamentSize(tournamentSize);

        parameters.evolution.populationSize =
            static_cast<std::size_t>(populationSize);

        parameters.evolution.generationCount =
            static_cast<std::size_t>(generationCount);

        parameters.evolution.tournamentSize = tournamentSize;

        const int progressEvery = ReadInt(
            config,
            "ProgressEvery",
            static_cast<int>(parameters.evolution.progressInterval));

        if (progressEvery < 0)
        {
            throw std::invalid_argument(
                "BNTGP configuration: ProgressEvery cannot be negative.");
        }

        parameters.evolution.progressInterval =
            static_cast<std::size_t>(progressEvery);

        double parameterMutationProbability = ReadDouble(
            config,
            "MutationProbParam",
            parameters.variation.parameterMutationProbability);

        double structuralMutationProbability = ReadDouble(
            config,
            "MutationProbStruct",
            parameters.variation.structuralMutationProbability);

        const double generalMutationFallback = ReadDouble(
            config,
            "MutationProb",
            parameterMutationProbability);

        parameterMutationProbability = ReadDouble(
            config,
            "ParamMutationProb",
            generalMutationFallback);

        structuralMutationProbability = ReadDouble(
            config,
            "StructMutationProb",
            structuralMutationProbability);

        const double crossoverProbability = ReadDouble(
            config,
            "CrossoverProb",
            parameters.variation.crossoverProbability);

        ValidateProbability(
            crossoverProbability,
            "CrossoverProb");

        ValidateProbability(
            parameterMutationProbability,
            "parameter mutation probability");

        ValidateProbability(
            structuralMutationProbability,
            "structural mutation probability");

        parameters.variation.crossoverProbability =
            crossoverProbability;

        parameters.variation.parameterMutationProbability =
            parameterMutationProbability;

        parameters.variation.structuralMutationProbability =
            structuralMutationProbability;

        std::string choice;

        if (ReadUpperString(config, "StructuralMutationMode", choice))
        {
            if (choice == "PERNODE")
                parameters.variation.structuralMutationMode =
                    StructuralMutationMode::PER_NODE;
            else if (choice == "PERINDIVIDUAL")
                parameters.variation.structuralMutationMode =
                    StructuralMutationMode::PER_INDIVIDUAL;
            else
                ThrowBadChoice(
                    "StructuralMutationMode", "PERNODE, PERINDIVIDUAL");
        }

        if (ReadUpperString(config, "MacroDonor", choice))
        {
            if (choice == "GROW")
                parameters.variation.smallStructuralDonor = false;
            else if (choice == "SMALL")
                parameters.variation.smallStructuralDonor = true;
            else
                ThrowBadChoice("MacroDonor", "GROW, SMALL");
        }

        parameters.variation.pruneDepth = ReadInt(
            config,
            "PruneDepth",
            parameters.variation.pruneDepth);

        if (parameters.variation.pruneDepth < 0)
        {
            throw std::invalid_argument(
                "BNTGP configuration: PruneDepth cannot be negative "
                "(0 = off).");
        }

        if (ReadUpperString(config, "InitialGenerator", choice))
        {
            if (choice == "DEFAULT")
                parameters.tree.initialGenerator =
                    InitialTreeGenerator::DEFAULT;
            else if (choice == "CVRPTW")
                parameters.tree.initialGenerator =
                    InitialTreeGenerator::CVRPTW;
            else
                ThrowBadChoice("InitialGenerator", "DEFAULT, CVRPTW");
        }

        if (ReadUpperString(config, "ConstantStyle", choice))
        {
            if (choice == "DEFAULT")
                parameters.sampling.constantStyle =
                    gp::ConstantStyle::DEFAULT;
            else if (choice == "CVRPTW")
                parameters.sampling.constantStyle =
                    gp::ConstantStyle::CVRPTW;
            else
                ThrowBadChoice("ConstantStyle", "DEFAULT, CVRPTW");
        }

        parameters.sampling.constantMinimum = ReadDouble(
            config, "ConstantMin", parameters.sampling.constantMinimum);
        parameters.sampling.constantMaximum = ReadDouble(
            config, "ConstantMax", parameters.sampling.constantMaximum);
        parameters.sampling.constantSigma = ReadDouble(
            config, "ConstantSigma", parameters.sampling.constantSigma);
        parameters.sampling.pruneLeafFeatureProbability = ReadDouble(
            config,
            "PruneLeafFeatureProbability",
            parameters.sampling.pruneLeafFeatureProbability);

        if (!std::isfinite(parameters.sampling.constantMinimum)
                || !std::isfinite(parameters.sampling.constantMaximum)
                || parameters.sampling.constantMinimum >=
                    parameters.sampling.constantMaximum)
        {
            throw std::invalid_argument(
                "BNTGP configuration: ConstantMin must be smaller than "
                "ConstantMax.");
        }

        if (!std::isfinite(parameters.sampling.constantSigma)
                || parameters.sampling.constantSigma <= 0.0)
        {
            throw std::invalid_argument(
                "BNTGP configuration: ConstantSigma must be greater "
                "than zero.");
        }

        ValidateProbability(
            parameters.sampling.pruneLeafFeatureProbability,
            "PruneLeafFeatureProbability");

        const int maximumDepth = ReadInt(
            config,
            "MaxDepth",
            parameters.tree.maximumDepth);

        ValidateMaximumTreeDepth(maximumDepth);

        parameters.tree.maximumDepth = maximumDepth;

        const int initialDepth = ReadInt(config, "InitialTreeMaxDepth", parameters.tree.maximumDepth);
        ValidateMaximumTreeDepth(initialDepth);
        parameters.tree.maximumDepth = initialDepth;

        parameters.tree.initialMinimumDepth = ReadInt(config, "InitialTreeMinDepth", parameters.tree.initialMinimumDepth);
        parameters.tree.minimumDepth = ReadInt(config, "MinTreeDepth", parameters.tree.minimumDepth);
        parameters.tree.maximumOffspringDepth = ReadInt(config, "MaxOffspringDepth", parameters.tree.maximumOffspringDepth);
        if (parameters.tree.initialMinimumDepth < 0
                || parameters.tree.initialMinimumDepth > parameters.tree.maximumDepth)
            throw std::invalid_argument(
                "BNTGP configuration: InitialTreeMinDepth must be in [0, InitialTreeMaxDepth].");
        if (parameters.tree.minimumDepth < 0
                || parameters.tree.minimumDepth > parameters.tree.maximumOffspringDepth)
            throw std::invalid_argument(
                "BNTGP configuration: MinTreeDepth must be in [0, MaxOffspringDepth].");
        parameters.tree.softDepthEnabled = ReadBoolean(config, "SoftDepthEnabled", parameters.tree.softDepthEnabled);
        parameters.tree.softDepthFreeEdges = ReadInt(config, "SoftDepthFreeEdges", parameters.tree.softDepthFreeEdges);
        parameters.tree.softDepthMakespanPenalty = ReadDouble(config, "SoftDepthMakespanPenalty", parameters.tree.softDepthMakespanPenalty);
        parameters.tree.softDepthCostPenalty = ReadDouble(config, "SoftDepthCostPenalty", parameters.tree.softDepthCostPenalty);
        if (parameters.tree.softDepthFreeEdges < 0 || !std::isfinite(parameters.tree.softDepthMakespanPenalty)
                || !std::isfinite(parameters.tree.softDepthCostPenalty)
                || parameters.tree.softDepthMakespanPenalty < 0.0 || parameters.tree.softDepthCostPenalty < 0.0)
            throw std::invalid_argument("BNTGP: invalid SOFT depth penalty configuration");

        // FeatureSet: DEFAULT = the per-problem mask, ALL = every feature,
        // otherwise a named set of the problem (e.g. MS-RCPSP "R23").
        std::string featureSet;
        if (config.TakeValue("FeatureSet", featureSet))
        {
            std::transform(featureSet.begin(), featureSet.end(), featureSet.begin(),
                [](unsigned char ch){return static_cast<char>(std::toupper(ch));});
            const gp::RuntimeFeatureCatalog& catalog = gp::activeFeatureCatalog();
            if (featureSet == "DEFAULT") parameters.enabledFeatures = defaults.enabledFeatures;
            else if (featureSet == "FULL30" || featureSet == "ALL" || featureSet == "FULL" || featureSet == "R30")
                parameters.enabledFeatures = gp::allFeaturesMask(catalog);
            else
            {
                bool found = false;
                for (std::size_t i = 0U; i < catalog.namedSetCount; ++i)
                {
                    if (catalog.namedSets[i].name == featureSet)
                    {
                        parameters.enabledFeatures = catalog.namedSets[i].mask;
                        found = true;
                        break;
                    }
                }
                if (!found)
                    throw std::invalid_argument(
                        "BNTGP: FeatureSet '" + featureSet + "' is not defined for the selected problem "
                        "(use DEFAULT, ALL or a problem-specific set such as R23)");
            }
        }
        std::string enabledFeatures;
        if (config.TakeValue("EnabledFeatures", enabledFeatures)) {
            parameters.enabledFeatures.fill(false);
            gp::applyFeatureList(parameters.enabledFeatures, enabledFeatures, true);
        }
        std::string disabledFeatures;
        if (config.TakeValue("DisabledFeatures", disabledFeatures))
            gp::applyFeatureList(parameters.enabledFeatures, disabledFeatures, false);

        parameters.logging.enabled = ReadBoolean(
            config,
            "EnableLoggers",
            parameters.logging.enabled);

        parameters.logging.nodeStatistics.enabled = ReadBoolean(
            config,
            "LogNodeDistribution",
            parameters.logging.nodeStatistics.enabled);

        const int samplingInterval = ReadInt(
            config,
            "NodeStatsEvery",
            static_cast<int>(
                parameters.logging.nodeStatistics.samplingInterval));

        ValidateSamplingInterval(samplingInterval);

        parameters.logging.nodeStatistics.samplingInterval =
            static_cast<std::size_t>(samplingInterval);

        parameters.logging.nodeStatistics.useArchive = ReadBoolean(
            config,
            "NodeStatsUseArchive",
            parameters.logging.nodeStatistics.useArchive);

        parameters.logging.paretoLineage.enabled = ReadBoolean(
            config,
            "LogParetoLineage",
            parameters.logging.paretoLineage.enabled);

        const int paretoLineageSamplingInterval = ReadInt(
            config,
            "ParetoLineageEvery",
            static_cast<int>(
                parameters.logging.paretoLineage.samplingInterval));

        ValidatePositiveSamplingInterval(
            paretoLineageSamplingInterval,
            "ParetoLineageEvery");

        parameters.logging.paretoLineage.samplingInterval =
            static_cast<std::size_t>(
                paretoLineageSamplingInterval);

        parameters.logging.paretoLineage.acceptedOnly = ReadBoolean(
            config,
            "ParetoLineageAcceptedOnly",
            parameters.logging.paretoLineage.acceptedOnly);

        parameters.logging.paretoLineage.logArchiveDeltas = ReadBoolean(
            config,
            "ParetoArchiveDeltas",
            parameters.logging.paretoLineage.logArchiveDeltas);

        const int paretoLineageBufferKilobytes = ReadInt(
            config,
            "ParetoLineageBufferKB",
            static_cast<int>(
                parameters.logging.paretoLineage
                .streamBufferSizeBytes / 1024U));

        ValidateBufferSizeKilobytes(
            paretoLineageBufferKilobytes);

        parameters.logging.paretoLineage.streamBufferSizeBytes =
            static_cast<std::size_t>(
                paretoLineageBufferKilobytes) * 1024U;

        parameters.logging.objectiveStn.enabled = ReadBoolean(
            config,
            "LogObjectiveSTN",
            parameters.logging.objectiveStn.enabled);

        const int objectiveStnBufferKilobytes = ReadInt(
            config,
            "ObjectiveSTNBufferKB",
            static_cast<int>(
                parameters.logging.objectiveStn
                .streamBufferSizeBytes / 1024U));

        ValidatePositiveSamplingInterval(
            objectiveStnBufferKilobytes,
            "ObjectiveSTNBufferKB");

        parameters.logging.objectiveStn.streamBufferSizeBytes =
            static_cast<std::size_t>(
                objectiveStnBufferKilobytes) * 1024U;

        parameters.logging.fullTreeTrace.enabled = ReadBoolean(
            config,
            "LogFullTreeTrace",
            parameters.logging.fullTreeTrace.enabled);

        const int fullTreeTraceBufferKilobytes = ReadInt(
            config,
            "FullTreeTraceBufferKB",
            static_cast<int>(
                parameters.logging.fullTreeTrace
                .streamBufferSizeBytes / 1024U));

        ValidatePositiveSamplingInterval(
            fullTreeTraceBufferKilobytes,
            "FullTreeTraceBufferKB");

        parameters.logging.fullTreeTrace.streamBufferSizeBytes =
            static_cast<std::size_t>(
                fullTreeTraceBufferKilobytes) * 1024U;

        int configuredSeed = 0;

        if (config.TakeValue("Seed", configuredSeed))
        {
            parameters.seedOverride =
                static_cast<std::uint64_t>(configuredSeed);
        }

        return parameters;
    }
}
