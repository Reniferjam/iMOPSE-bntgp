#include <catch2/catch_test_macros.hpp>

#include "TreeBuilders.hpp"
#include "method/methods/MO/BNTGP/features/CVRPTW/CVRPTWTreeEvaluator.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeGenerator.hpp"

#include <vector>

using namespace testutil;

namespace
{
    double compiled(const gp::GPTree& tree, const cv::FeatureValues& values)
    {
        const cv::CompiledTree program(tree);
        std::vector<double> stack(program.stackSize());
        return program.evaluate(values, stack.data());
    }
}

TEST_CASE("evaluator: basic operators", "[evaluator]")
{
    cv::FeatureValues values;
    values[cv::FeatureId::DEMAND] = 6.0;
    values[cv::FeatureId::DISTANCE] = 2.0;

    SECTION("SUB keeps operand order")
    {
        gp::GPTree t;
        const auto a = feature(t, cv::FeatureId::DEMAND);
        const auto b = feature(t, cv::FeatureId::DISTANCE);
        t.setRoot(binary(t, gp::BinaryOp::SUB, a, b));
        CHECK(cv::evaluateTree(t, values) == 4.0);
        CHECK(compiled(t, values) == 4.0);
    }

    SECTION("DIV by zero gives 0")
    {
        gp::GPTree t;
        const auto a = feature(t, cv::FeatureId::DEMAND);
        const auto zero = constant(t, 0.0);
        t.setRoot(binary(t, gp::BinaryOp::DIV, a, zero));
        CHECK(cv::evaluateTree(t, values) == 0.0);
        CHECK(compiled(t, values) == 0.0);
    }

    SECTION("MIN and MAX")
    {
        gp::GPTree t;
        const auto a = feature(t, cv::FeatureId::DEMAND);
        const auto b = feature(t, cv::FeatureId::DISTANCE);
        t.setRoot(binary(t, gp::BinaryOp::MIN, a, b));
        CHECK(compiled(t, values) == 2.0);

        gp::GPTree u;
        const auto c = feature(u, cv::FeatureId::DEMAND);
        const auto d = feature(u, cv::FeatureId::DISTANCE);
        u.setRoot(binary(u, gp::BinaryOp::MAX, c, d));
        CHECK(compiled(u, values) == 6.0);
    }

    SECTION("unary NEG and ABS")
    {
        gp::GPTree t;
        const auto a = constant(t, -3.0);
        t.setRoot(unary(t, gp::UnaryOp::ABS, unary(t, gp::UnaryOp::NEG, a)));
        CHECK(cv::evaluateTree(t, values) == 3.0);
        CHECK(compiled(t, values) == 3.0);
    }

    SECTION("a single leaf")
    {
        gp::GPTree t;
        t.setRoot(constant(t, 1.5));
        CHECK(compiled(t, values) == 1.5);
    }
}

TEST_CASE("evaluator: compiled equals recursive on random trees", "[evaluator]")
{
    useCvrptwCatalog();
    std::mt19937 rng(12345);

    for (int i = 0; i < 300; ++i)
    {
        const gp::GPTree tree = (i % 2 == 0)
            ? gp::generateRandomPairTree(rng, 6)
            : gp::generateCvrptwInitialTree(rng, 5);

        cv::FeatureValues values;
        std::uniform_real_distribution<double> u(-1.0, 1.0);
        for (std::size_t k = 0; k < cv::FeatureCount; ++k)
        {
            values[static_cast<gp::FeatureIndex>(k)] = u(rng);
        }

        REQUIRE(compiled(tree, values) == cv::evaluateTree(tree, values));
    }
}

TEST_CASE("evaluator: a deep chain compiles without recursion", "[evaluator]")
{
    const gp::GPTree tree = chain(50000);
    cv::FeatureValues values;
    values[cv::FeatureId::DISTANCE] = 1.0;
    values[cv::FeatureId::DEMAND] = 2.0;

    CHECK(compiled(tree, values) == 1.0 + 2.0 * 50000);
}
