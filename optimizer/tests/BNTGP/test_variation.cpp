#include <catch2/catch_test_macros.hpp>

#include "TreeBuilders.hpp"
#include "method/methods/MO/BNTGP/evolution/BNTGPVariation.hpp"
#include "method/methods/MO/BNTGP/gp/GPSamplingSettings.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeGenerator.hpp"

#include <algorithm>
#include <vector>

using namespace testutil;
using bntgp::BNTGPIndividual;
using bntgp::BNTGPVariation;
using bntgp::StructuralMutationMode;
using bntgp::VariationParameters;

namespace
{
    VariationParameters cvrptwVariation(const int pruneDepth)
    {
        VariationParameters p;
        p.crossoverProbability = 0.75;
        p.parameterMutationProbability = 0.018;
        p.structuralMutationProbability = 0.065;
        p.structuralMutationMode = StructuralMutationMode::PER_INDIVIDUAL;
        p.smallStructuralDonor = true;
        p.pruneDepth = pruneDepth;
        return p;
    }

    VariationParameters noVariation(const int pruneDepth)
    {
        VariationParameters p;
        p.crossoverProbability = 0.0;
        p.parameterMutationProbability = 0.0;
        p.structuralMutationProbability = 0.0;
        p.pruneDepth = pruneDepth;
        return p;
    }
}

TEST_CASE("variation: prune cuts an over-deep child to pruneDepth", "[variation][pruning]")
{
    useCvrptwCatalog();
    gp::configureGPSampling(gp::GPSamplingSettings{});
    std::mt19937 rng(1);

    BNTGPVariation variation(noVariation(8), 5);

    BNTGPIndividual a{ chain(60) };
    BNTGPIndividual b{ chain(25) };
    variation.apply(a, b, rng);

    CHECK(a.tree().depth() <= 9U);
    CHECK(b.tree().depth() <= 9U);
    CHECK(a.tree().isStructurallySound());
    CHECK(b.tree().isStructurallySound());
}

TEST_CASE("variation: pruneDepth 0 switches pruning off", "[variation][pruning]")
{
    useCvrptwCatalog();
    std::mt19937 rng(2);

    BNTGPVariation variation(noVariation(0), 5);

    BNTGPIndividual a{ chain(60) };
    BNTGPIndividual b{ chain(25) };
    variation.apply(a, b, rng);

    CHECK(a.tree().depth() == 61U);
    CHECK(b.tree().depth() == 26U);
}

TEST_CASE("variation: a tree within the limit is not rewritten by pruning", "[variation][pruning]")
{
    useCvrptwCatalog();
    std::mt19937 rng(3);

    BNTGPVariation variation(noVariation(8), 5);

    BNTGPIndividual a{ chain(5) };
    BNTGPIndividual b{ chain(8) };
    const std::size_t nodesA = a.tree().nodeCount();
    const std::size_t nodesB = b.tree().nodeCount();
    variation.apply(a, b, rng);

    CHECK(a.tree().nodeCount() == nodesA);
    CHECK(b.tree().nodeCount() == nodesB);
}

TEST_CASE("variation: depth never exceeds the prune depth over many generations", "[variation][pruning][regression]")
{
    useCvrptwCatalog();
    gp::GPSamplingSettings sampling;
    sampling.constantStyle = gp::ConstantStyle::CVRPTW;
    sampling.constantMinimum = -10.0;
    sampling.constantMaximum = 10.0;
    sampling.constantSigma = 0.5;
    sampling.pruneLeafFeatureProbability = 0.5;
    gp::configureGPSampling(sampling);

    std::mt19937 rng(4);
    BNTGPVariation variation(cvrptwVariation(8), 5);

    std::vector<BNTGPIndividual> population;
    for (int i = 0; i < 50; ++i)
    {
        population.emplace_back(gp::generateCvrptwInitialTree(rng, 5));
    }

    std::size_t largest = 0U;
    for (int generation = 0; generation < 300; ++generation)
    {
        for (std::size_t i = 0; i + 1 < population.size(); i += 2)
        {
            variation.apply(population[i], population[i + 1], rng);
        }

        for (const BNTGPIndividual& individual : population)
        {
            REQUIRE(individual.tree().depth() <= 9U);
            REQUIRE(individual.tree().isStructurallySound());
            largest = std::max(largest, individual.tree().nodeCount());
        }
    }

    CHECK(largest <= 511U);

    gp::configureGPSampling(gp::GPSamplingSettings{});
}

TEST_CASE("variation: the trace reports a selected crossover", "[variation]")
{
    useCvrptwCatalog();
    std::mt19937 rng(5);

    VariationParameters p = noVariation(8);
    p.crossoverProbability = 1.0;
    BNTGPVariation variation(p, 5);

    BNTGPIndividual a{ gp::generateCvrptwInitialTree(rng, 5) };
    BNTGPIndividual b{ gp::generateCvrptwInitialTree(rng, 5) };

    bntgp::BNTGPVariationTrace trace;
    variation.apply(a, b, rng, &trace);

    CHECK(trace.crossoverSelected);
}
