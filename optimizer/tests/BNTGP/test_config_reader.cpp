#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "TreeBuilders.hpp"
#include "method/configMap/SConfigMap.h"
#include "method/methods/MO/BNTGP/config/BNTGPConfigReader.hpp"

#include <fstream>
#include <initializer_list>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

using namespace testutil;
using namespace bntgp;
using Catch::Matchers::WithinAbs;

namespace
{
    SConfigMap configOf(std::initializer_list<std::pair<const char*, const char*>> lines)
    {
        SConfigMap config;
        for (const auto& line : lines) config.AddLine(line.first, line.second);
        return config;
    }

    BNTGPParameters read(std::initializer_list<std::pair<const char*, const char*>> lines)
    {
        useCvrptwCatalog();
        return ReadBNTGPConfiguration(configOf(lines), BNTGPParameters{});
    }
}

TEST_CASE("config: an empty file keeps the given defaults", "[config]")
{
    BNTGPParameters defaults;
    defaults.evolution.populationSize = 77;
    defaults.variation.pruneDepth = 6;

    useCvrptwCatalog();
    const BNTGPParameters p = ReadBNTGPConfiguration(SConfigMap{}, defaults);

    CHECK(p.evolution.populationSize == 77U);
    CHECK(p.variation.pruneDepth == 6);
}

TEST_CASE("config: values override the defaults", "[config]")
{
    const BNTGPParameters p = read({
        { "PopulationSize", "30" }, { "Generations", "12" }, { "TournamentSize", "3" },
        { "CrossoverProb", "0.5" }, { "MutationProbParam", "0.02" }, { "MutationProbStruct", "0.07" },
        { "PruneDepth", "8" }, { "Seed", "5" },
    });

    CHECK(p.evolution.populationSize == 30U);
    CHECK(p.evolution.generationCount == 12U);
    CHECK(p.evolution.tournamentSize == 3);
    CHECK_THAT(p.variation.crossoverProbability, WithinAbs(0.5, 1e-12));
    CHECK_THAT(p.variation.parameterMutationProbability, WithinAbs(0.02, 1e-12));
    CHECK_THAT(p.variation.structuralMutationProbability, WithinAbs(0.07, 1e-12));
    CHECK(p.variation.pruneDepth == 8);
    REQUIRE(p.seedOverride.has_value());
    CHECK(*p.seedOverride == 5U);
}

TEST_CASE("config: InitialTreeMaxDepth wins over MaxDepth", "[config]")
{
    CHECK(read({ { "MaxDepth", "8" } }).tree.maximumDepth == 8);
    CHECK(read({ { "InitialTreeMaxDepth", "5" } }).tree.maximumDepth == 5);
    CHECK(read({ { "MaxDepth", "8" }, { "InitialTreeMaxDepth", "5" } }).tree.maximumDepth == 5);
}

TEST_CASE("config: word values are case-insensitive", "[config]")
{
    const BNTGPParameters p = read({
        { "StructuralMutationMode", "PerIndividual" }, { "MacroDonor", "small" },
        { "InitialGenerator", "Cvrptw" }, { "ConstantStyle", "cVrPtW" },
    });

    CHECK(p.variation.structuralMutationMode == StructuralMutationMode::PER_INDIVIDUAL);
    CHECK(p.variation.smallStructuralDonor);
    CHECK(p.tree.initialGenerator == InitialTreeGenerator::CVRPTW);
    CHECK(p.sampling.constantStyle == gp::ConstantStyle::CVRPTW);

    CHECK(read({ { "StructuralMutationMode", "PERNODE" } }).variation.structuralMutationMode
          == StructuralMutationMode::PER_NODE);
    CHECK_FALSE(read({ { "MacroDonor", "GROW" } }).variation.smallStructuralDonor);
}

TEST_CASE("config: sampling values", "[config]")
{
    const BNTGPParameters p = read({
        { "ConstantMin", "-10" }, { "ConstantMax", "10" }, { "ConstantSigma", "0.5" },
        { "PruneLeafFeatureProbability", "0.5" },
    });

    CHECK(p.sampling.constantMinimum == -10.0);
    CHECK(p.sampling.constantMaximum == 10.0);
    CHECK(p.sampling.constantSigma == 0.5);
    CHECK(p.sampling.pruneLeafFeatureProbability == 0.5);
}

TEST_CASE("config: invalid values are rejected", "[config]")
{
    CHECK_THROWS_AS(read({ { "PopulationSize", "0" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "Generations", "-1" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "TournamentSize", "0" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "CrossoverProb", "1.5" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "MutationProbStruct", "-0.1" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "PruneDepth", "-1" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "MaxDepth", "0" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "ConstantMin", "5" }, { "ConstantMax", "5" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "ConstantSigma", "0" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "PruneLeafFeatureProbability", "2" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "StructuralMutationMode", "SOMETIMES" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "MacroDonor", "HUGE" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "InitialGenerator", "FANCY" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "ConstantStyle", "ODD" } }), std::invalid_argument);
    CHECK_THROWS_AS(read({ { "SoftDepthMakespanPenalty", "-1" } }), std::invalid_argument);
}

TEST_CASE("config: feature sets", "[config]")
{
    const BNTGPParameters all = read({ { "FeatureSet", "ALL" } });
    for (std::size_t i = 0; i < cv::FeatureCount; ++i)
    {
        CHECK(all.enabledFeatures[i]);
    }

    CHECK_THROWS_AS(read({ { "FeatureSet", "NO_SUCH_SET" } }), std::invalid_argument);
}

TEST_CASE("config: the shipped BNTGP_CVRPTW.cfg is the Rust reference setup", "[config][regression]")
{
    std::ifstream file(std::string(IMOPSE_CONFIG_DIR) + "/methods/BNTGP/BNTGP_CVRPTW.cfg");
    REQUIRE(file.is_open());

    SConfigMap config;
    std::string line;
    while (std::getline(file, line))
    {
        std::istringstream stream(line);
        std::string key, value;
        if (!(stream >> key >> value) || key[0] == '#' || key == "MethodName") continue;
        config.AddLine(key, value);
    }

    useCvrptwCatalog();
    const BNTGPParameters p = ReadBNTGPConfiguration(config, BNTGPParameters{});

    CHECK(p.evolution.populationSize == 50U);
    CHECK(p.evolution.generationCount == 2000U);
    CHECK(p.evolution.tournamentSize == 4);
    CHECK_THAT(p.variation.crossoverProbability, WithinAbs(0.75, 1e-12));
    CHECK_THAT(p.variation.parameterMutationProbability, WithinAbs(0.018, 1e-12));
    CHECK_THAT(p.variation.structuralMutationProbability, WithinAbs(0.065, 1e-12));
    CHECK(p.tree.maximumDepth == 5);
    CHECK(p.variation.pruneDepth == 8);
    CHECK_FALSE(p.tree.softDepthEnabled);
    CHECK_FALSE(p.logging.enabled);
}
