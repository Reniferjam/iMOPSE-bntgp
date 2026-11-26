#include <catch2/catch_test_macros.hpp>

#include "TreeBuilders.hpp"
#include "method/methods/MO/BNTGP/gp/GPSamplingSettings.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeGenerator.hpp"
#include "method/methods/MO/BNTGP/operators/crossover/GPTreeCrossover.hpp"
#include "method/methods/MO/BNTGP/operators/mutation/GPTreeParameterMutation.hpp"
#include "method/methods/MO/BNTGP/operators/mutation/GPTreeStructuralMutation.hpp"

using namespace testutil;
using bntgp::BNTGPIndividual;

namespace
{
    BNTGPIndividual makeIndividual(std::mt19937& rng)
    {
        return BNTGPIndividual{ gp::generateCvrptwInitialTree(rng, 5) };
    }
}

TEST_CASE("structural mutation per individual: probability 0 changes nothing", "[mutation]")
{
    useCvrptwCatalog();
    std::mt19937 rng(1);
    gp::GPTreeStructuralMutation mutation;

    BNTGPIndividual individual = makeIndividual(rng);
    const std::size_t before = individual.tree().nodeCount();

    const auto result = mutation.applySingle(individual, 0.0, rng);

    CHECK(result.appliedReplacementCount == 0U);
    CHECK(individual.tree().nodeCount() == before);
}

TEST_CASE("structural mutation per individual: result stays sound and keeps a feature", "[mutation]")
{
    useCvrptwCatalog();
    std::mt19937 rng(2);
    gp::GPTreeStructuralMutation mutation;

    for (int i = 0; i < 500; ++i)
    {
        BNTGPIndividual individual = makeIndividual(rng);
        (void)mutation.applySingle(individual, 1.0, rng);

        REQUIRE(individual.tree().isStructurallySound());
        REQUIRE(individual.tree().hasAnyFeature());
    }
}

TEST_CASE("structural mutation per individual: no systematic growth", "[mutation][regression]")
{
    useCvrptwCatalog();
    std::mt19937 rng(3);
    gp::GPTreeStructuralMutation mutation;

    constexpr int Trials = 5000;
    double before = 0.0;
    double after = 0.0;

    for (int i = 0; i < Trials; ++i)
    {
        BNTGPIndividual individual = makeIndividual(rng);
        before += static_cast<double>(individual.tree().nodeCount());
        (void)mutation.applySingle(individual, 1.0, rng);
        after += static_cast<double>(individual.tree().nodeCount());
    }

    CHECK(after / Trials < before / Trials * 1.15);
}

TEST_CASE("structural mutation per node: stays sound with large donors", "[mutation]")
{
    useCvrptwCatalog();
    gp::configureGPSampling(gp::GPSamplingSettings{});
    std::mt19937 rng(4);
    gp::GPTreeStructuralMutation mutation;

    BNTGPIndividual individual{ chain(6) };
    const auto result = mutation.apply(individual, 8, 1.0, rng, false);

    CHECK(result.selectedNodeCount > 0U);
    CHECK(individual.tree().isStructurallySound());
}

TEST_CASE("crossover: both children stay sound", "[crossover]")
{
    useCvrptwCatalog();
    std::mt19937 rng(5);
    gp::GPTreeCrossover crossover;

    for (int i = 0; i < 500; ++i)
    {
        BNTGPIndividual a = makeIndividual(rng);
        BNTGPIndividual b = makeIndividual(rng);

        crossover.apply(a, b, 8, rng);

        REQUIRE(a.tree().isStructurallySound());
        REQUIRE(b.tree().isStructurallySound());
    }
}

TEST_CASE("crossover does not enforce maximumDepth", "[crossover][regression]")
{
    useCvrptwCatalog();
    std::mt19937 rng(6);
    gp::GPTreeCrossover crossover;

    BNTGPIndividual a{ chain(60) };
    BNTGPIndividual b{ chain(60) };

    crossover.apply(a, b, 3, rng);

    CHECK(std::max(a.tree().depth(), b.tree().depth()) > 4U);
}

TEST_CASE("parameter mutation: probability 0 leaves the tree untouched", "[mutation]")
{
    useCvrptwCatalog();
    std::mt19937 rng(7);

    BNTGPIndividual individual = makeIndividual(rng);
    const gp::GPTree before = individual.tree();

    const std::size_t changed = gp::mutateTreeParameters(individual, 0.0, rng);

    CHECK(changed == 0U);
    REQUIRE(individual.tree().nodeCount() == before.nodeCount());
    for (std::size_t i = 0; i < before.nodeCount(); ++i)
    {
        const auto idx = static_cast<gp::NodeIndex>(i);
        CHECK(individual.tree().node(idx).constant == before.node(idx).constant);
        CHECK(individual.tree().node(idx).feature == before.node(idx).feature);
    }
}

TEST_CASE("parameter mutation: constants stay in the CVRPTW range", "[mutation]")
{
    useCvrptwCatalog();
    gp::GPSamplingSettings s;
    s.constantStyle = gp::ConstantStyle::CVRPTW;
    s.constantMinimum = -10.0;
    s.constantMaximum = 10.0;
    s.constantSigma = 0.5;
    gp::configureGPSampling(s);
    std::mt19937 rng(8);

    for (int i = 0; i < 200; ++i)
    {
        BNTGPIndividual individual = makeIndividual(rng);
        (void)gp::mutateTreeParameters(individual, 1.0, rng);

        for (const gp::GPNode& node : individual.tree().nodes())
        {
            if (node.kind == gp::NodeKind::CONST)
            {
                REQUIRE(node.constant >= -10.0);
                REQUIRE(node.constant <= 10.0);
            }
        }
    }
    gp::configureGPSampling(gp::GPSamplingSettings{});
}
