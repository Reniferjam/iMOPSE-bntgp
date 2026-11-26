#include <catch2/catch_test_macros.hpp>

#include "TreeBuilders.hpp"
#include "method/methods/MO/BNTGP/gp/GPSamplingSettings.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeGenerator.hpp"

#include <cmath>

using namespace testutil;

namespace
{
    gp::GPSamplingSettings cvrptwSampling()
    {
        gp::GPSamplingSettings s;
        s.constantStyle = gp::ConstantStyle::CVRPTW;
        s.constantMinimum = -10.0;
        s.constantMaximum = 10.0;
        s.constantSigma = 0.5;
        s.pruneLeafFeatureProbability = 0.5;
        return s;
    }
}

TEST_CASE("generator: default trees are sound and within the depth", "[generator]")
{
    useCvrptwCatalog();
    gp::configureGPSampling(gp::GPSamplingSettings{});
    std::mt19937 rng(1);

    for (int i = 0; i < 300; ++i)
    {
        const gp::GPTree tree = gp::generateRandomPairTree(rng, 8);
        REQUIRE(tree.isStructurallySound());
        REQUIRE(tree.depth() <= 9U);
    }
}

TEST_CASE("generator: CVRPTW initial trees are small and rooted in an operator", "[generator]")
{
    useCvrptwCatalog();
    gp::configureGPSampling(cvrptwSampling());
    std::mt19937 rng(2);

    for (int i = 0; i < 500; ++i)
    {
        const gp::GPTree tree = gp::generateCvrptwInitialTree(rng, 5);
        REQUIRE(tree.isStructurallySound());
        REQUIRE(tree.depth() <= 6U);
        REQUIRE(tree.node(tree.rootIndex()).kind == gp::NodeKind::BINARY);
    }
    gp::configureGPSampling(gp::GPSamplingSettings{});
}

TEST_CASE("generator: CVRPTW constants lie in [-10, 10] and are rounded to 0.001", "[generator]")
{
    gp::configureGPSampling(cvrptwSampling());
    std::mt19937 rng(3);

    for (int i = 0; i < 2000; ++i)
    {
        const double c = gp::sampleCvrptwNewConstant(rng);
        REQUIRE(c >= -10.0);
        REQUIRE(c <= 10.0);
        REQUIRE(std::fabs(c * 1000.0 - std::round(c * 1000.0)) < 1e-6);
    }
    gp::configureGPSampling(gp::GPSamplingSettings{});
}

TEST_CASE("generator: the same seed gives the same tree", "[generator]")
{
    useCvrptwCatalog();
    gp::configureGPSampling(cvrptwSampling());

    std::mt19937 a(99), b(99);
    const gp::GPTree x = gp::generateCvrptwInitialTree(a, 5);
    const gp::GPTree y = gp::generateCvrptwInitialTree(b, 5);

    REQUIRE(x.nodeCount() == y.nodeCount());
    for (std::size_t i = 0; i < x.nodeCount(); ++i)
    {
        const auto& p = x.node(static_cast<gp::NodeIndex>(i));
        const auto& q = y.node(static_cast<gp::NodeIndex>(i));
        CHECK(p.kind == q.kind);
        CHECK(p.constant == q.constant);
        CHECK(p.feature == q.feature);
    }
    gp::configureGPSampling(gp::GPSamplingSettings{});
}

TEST_CASE("generator: appendSmallRandomSubtree is small on average", "[generator]")
{
    useCvrptwCatalog();
    gp::configureGPSampling(cvrptwSampling());
    std::mt19937 rng(4);

    constexpr int Trials = 20000;
    double totalNodes = 0.0;

    for (int i = 0; i < Trials; ++i)
    {
        gp::GPTree host;
        const gp::NodeIndex root = gp::appendSmallRandomSubtree(rng, host);
        host.setRoot(root);
        REQUIRE(host.isStructurallySound());
        totalNodes += static_cast<double>(host.nodeCount());
    }

    const double mean = totalNodes / Trials;
    CHECK(mean > 2.5);
    CHECK(mean < 3.5);
    gp::configureGPSampling(gp::GPSamplingSettings{});
}
