#include <catch2/catch_test_macros.hpp>

#include "TreeBuilders.hpp"
#include "method/methods/MO/BNTGP/gp/GPSamplingSettings.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeDepthLimiter.hpp"

using namespace testutil;

TEST_CASE("depth limiter: a tree within the limit is left alone", "[pruning]")
{
    useCvrptwCatalog();
    std::mt19937 rng(1);
    gp::GPTreeDepthLimiter limiter;

    gp::GPTree tree = chain(8);
    const std::size_t before = tree.nodeCount();

    limiter.clamp(tree, 8, rng);

    CHECK(tree.nodeCount() == before);
    CHECK(tree.depth() == 9U);
}

TEST_CASE("depth limiter: a deep chain is cut to the limit", "[pruning]")
{
    useCvrptwCatalog();
    gp::configureGPSampling(gp::GPSamplingSettings{});
    std::mt19937 rng(2);
    gp::GPTreeDepthLimiter limiter;

    for (const int levels : { 9, 20, 200, 3000 })
    {
        gp::GPTree tree = chain(levels);
        limiter.clamp(tree, 8, rng);

        INFO("levels = " << levels);
        CHECK(tree.isStructurallySound());
        CHECK(tree.depth() <= 9U);
        CHECK(tree.hasAnyFeature());
        CHECK(tree.nodeCount() < 600U);
    }
}

TEST_CASE("depth limiter: result is deterministic for a seed", "[pruning]")
{
    useCvrptwCatalog();
    gp::GPTreeDepthLimiter limiter;

    gp::GPTree a = chain(40), b = chain(40);
    std::mt19937 r1(5), r2(5);
    limiter.clamp(a, 6, r1);
    limiter.clamp(b, 6, r2);

    REQUIRE(a.nodeCount() == b.nodeCount());
    for (std::size_t i = 0; i < a.nodeCount(); ++i)
    {
        const auto idx = static_cast<gp::NodeIndex>(i);
        CHECK(a.node(idx).kind == b.node(idx).kind);
        CHECK(a.node(idx).constant == b.node(idx).constant);
    }
}
