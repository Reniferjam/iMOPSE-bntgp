#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "TreeBuilders.hpp"
#include "factories/problem/CVRPTW/CCVRPTWFactory.h"
#include "method/methods/MO/BNTGP/decoding/CVRPTW/BNTGPCVRPTWDecoder.hpp"
#include "method/methods/MO/BNTGP/gp/GPTreeGenerator.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

using namespace testutil;
using bntgp_cvrptw::decoding::cvrptw::BNTGPCVRPTWDecoder;
using bntgp::BNTGPEvaluation;
using bntgp::TreeParameters;
using Catch::Matchers::WithinAbs;

namespace
{
    struct Customer
    {
        double x, y;
        int demand;
        double ready, due, service;
    };

    std::unique_ptr<CCVRPTW> loadInstance(
        const std::string& name, const int fleet, const int capacity,
        const std::vector<Customer>& nodes)
    {
        const std::filesystem::path path = std::filesystem::temp_directory_path() / (name + ".txt");
        {
            std::ofstream out(path);
            out << name << "\n\nVEHICLE\nNUMBER     CAPACITY\n  " << fleet << "  " << capacity
                << "\n\nCUSTOMER\nCUST NO.  XCOORD.  YCOORD.  DEMAND  READY TIME  DUE DATE  SERVICE TIME\n\n";
            for (std::size_t i = 0; i < nodes.size(); ++i)
            {
                const Customer& c = nodes[i];
                out << i << " " << c.x << " " << c.y << " " << c.demand << " "
                    << c.ready << " " << c.due << " " << c.service << "\n";
            }
        }
        return std::unique_ptr<CCVRPTW>(CCVRPTWFactory::CreateCVRPTW(path.string().c_str()));
    }

    std::unique_ptr<CCVRPTW> lineInstance(const int fleet, const int capacity)
    {
        return loadInstance("bntgp_test_line", fleet, capacity, {
            { 0, 0, 0, 0, 1000, 0 },
            { 10, 0, 10, 0, 45, 0 },
            { 20, 0, 10, 0, 1000, 0 },
            { 30, 0, 10, 0, 1000, 0 },
        });
    }

    TreeParameters plainParameters()
    {
        TreeParameters p;
        p.softDepthEnabled = false;
        return p;
    }

    gp::GPTree farthestFirstTree()
    {
        gp::GPTree t;
        const auto zero = constant(t, 0.0);
        const auto d = feature(t, cv::FeatureId::DISTANCE_FROM_DEPOT);
        t.setRoot(binary(t, gp::BinaryOp::SUB, zero, d));
        return t;
    }

    gp::GPTree oneRoutePerCustomerTree()
    {
        gp::GPTree t;
        t.setRoot(feature(t, cv::FeatureId::DISTANCE_FROM_DEPOT));
        return t;
    }

    gp::GPTree singleFeatureTree(const cv::FeatureId id)
    {
        gp::GPTree t;
        t.setRoot(feature(t, id));
        return t;
    }

    gp::GPTree constantTree(const double value)
    {
        gp::GPTree t;
        t.setRoot(constant(t, value));
        return t;
    }

    std::string instancePath(const char* file)
    {
        return std::string(IMOPSE_CONFIG_DIR) + "/problems/CVRPTW/" + file;
    }
}

TEST_CASE("decoder: one tour, hand-computed distance and delay", "[decoder]")
{
    auto problem = lineInstance(25, 200);
    BNTGPCVRPTWDecoder decoder(*problem, plainParameters());

    const BNTGPEvaluation e = decoder.decodeAndEvaluate(farthestFirstTree());

    CHECK(e.makespan == 60.0);
    CHECK(e.cost == 5.0);
}

TEST_CASE("decoder: capacity forces a second route", "[decoder]")
{
    auto problem = lineInstance(25, 20);
    BNTGPCVRPTWDecoder decoder(*problem, plainParameters());

    const BNTGPEvaluation e = decoder.decodeAndEvaluate(farthestFirstTree());

    CHECK(e.makespan == 80.0);
    CHECK(e.cost == 0.0);
}

TEST_CASE("decoder: routes above the fleet size cost 1000 each in both objectives", "[decoder]")
{
    auto problem = lineInstance(2, 200);
    BNTGPCVRPTWDecoder decoder(*problem, plainParameters());

    const BNTGPEvaluation e = decoder.decodeAndEvaluate(oneRoutePerCustomerTree());

    CHECK(e.makespan == 2.0 * (10 + 20 + 30) + 1000.0);
    CHECK(e.cost == 1000.0);
}

TEST_CASE("decoder: within the fleet there is no penalty", "[decoder]")
{
    auto problem = lineInstance(3, 200);
    BNTGPCVRPTWDecoder decoder(*problem, plainParameters());

    const BNTGPEvaluation e = decoder.decodeAndEvaluate(oneRoutePerCustomerTree());

    CHECK(e.makespan == 2.0 * (10 + 20 + 30));
    CHECK(e.cost == 0.0);
}

TEST_CASE("decoder: objectives are normalized with the problem's ranges", "[decoder]")
{
    auto problem = lineInstance(25, 200);
    BNTGPCVRPTWDecoder decoder(*problem, plainParameters());

    const BNTGPEvaluation e = decoder.decodeAndEvaluate(farthestFirstTree());

    const double min0 = problem->GetMinObjectiveValue(0), max0 = problem->GetMaxObjectiveValue(0);
    const double min1 = problem->GetMinObjectiveValue(1), max1 = problem->GetMaxObjectiveValue(1);

    CHECK_THAT(e.normalizedMakespan, WithinAbs((60.0 - min0) / (max0 - min0), 1e-9));
    CHECK_THAT(e.normalizedCost, WithinAbs((5.0 - min1) / (max1 - min1), 1e-9));
    CHECK_THAT(e.fitness, WithinAbs(e.normalizedMakespan + e.normalizedCost, 1e-12));
}

TEST_CASE("decoder: soft depth penalty only shifts the search values", "[decoder]")
{
    auto problem = lineInstance(25, 200);

    TreeParameters p;
    p.softDepthEnabled = true;
    p.softDepthFreeEdges = 9;
    p.softDepthMakespanPenalty = 0.1;
    p.softDepthCostPenalty = 10.0;
    BNTGPCVRPTWDecoder decoder(*problem, p);

    gp::GPTree deep = chain(20);
    const BNTGPEvaluation plain = BNTGPCVRPTWDecoder(*problem, plainParameters()).decodeAndEvaluate(deep);
    const BNTGPEvaluation penalized = decoder.decodeAndEvaluate(deep);

    CHECK(penalized.makespan == plain.makespan);
    CHECK(penalized.cost == plain.cost);
    CHECK_THAT(penalized.searchMakespan, WithinAbs(plain.makespan + 11 * 0.1, 1e-9));
    CHECK_THAT(penalized.searchCost, WithinAbs(plain.cost + 11 * 10.0, 1e-9));
    CHECK(penalized.fitness > plain.fitness);

    const BNTGPEvaluation shallow = decoder.decodeAndEvaluate(chain(9));
    CHECK(shallow.searchMakespan == shallow.makespan);
    CHECK(shallow.searchCost == shallow.cost);
}

TEST_CASE("decoder: CURRENT_TIME and WAITING_TIME are always 0 (as in the Rust reference)", "[decoder][regression]")
{
    auto problem = std::unique_ptr<CCVRPTW>(CCVRPTWFactory::CreateCVRPTW(instancePath("C101.txt").c_str()));
    BNTGPCVRPTWDecoder decoder(*problem, plainParameters());

    const BNTGPEvaluation zero = decoder.decodeAndEvaluate(constantTree(0.0));

    for (const cv::FeatureId id : { cv::FeatureId::CURRENT_TIME, cv::FeatureId::WAITING_TIME })
    {
        const BNTGPEvaluation e = decoder.decodeAndEvaluate(singleFeatureTree(id));
        CHECK(e.makespan == zero.makespan);
        CHECK(e.cost == zero.cost);
    }
}

TEST_CASE("decoder: TRAVEL_TIME and DELAY rank customers like DISTANCE (duplicates)", "[decoder][regression]")
{
    auto problem = std::unique_ptr<CCVRPTW>(CCVRPTWFactory::CreateCVRPTW(instancePath("C101.txt").c_str()));
    BNTGPCVRPTWDecoder decoder(*problem, plainParameters());

    const BNTGPEvaluation distance = decoder.decodeAndEvaluate(singleFeatureTree(cv::FeatureId::DISTANCE));

    for (const cv::FeatureId id : { cv::FeatureId::TRAVEL_TIME, cv::FeatureId::DELAY })
    {
        const BNTGPEvaluation e = decoder.decodeAndEvaluate(singleFeatureTree(id));
        CHECK(e.makespan == distance.makespan);
        CHECK(e.cost == distance.cost);
    }

    const BNTGPEvaluation zero = decoder.decodeAndEvaluate(constantTree(0.0));
    CHECK(zero.makespan != distance.makespan);
}

TEST_CASE("decoder: the Solomon instances load with the expected fleet and size", "[decoder][instances]")
{
    struct Expected { const char* file; int capacity; };
    const Expected expected[] = {
        { "C101.txt", 200 }, { "C201.txt", 700 }, { "R101.txt", 200 },
        { "R201.txt", 1000 }, { "RC101.txt", 200 }, { "RC201.txt", 1000 },
    };

    for (const Expected& e : expected)
    {
        INFO(e.file);
        auto problem = std::unique_ptr<CCVRPTW>(CCVRPTWFactory::CreateCVRPTW(instancePath(e.file).c_str()));
        const CCVRPTWTemplate& t = *problem->GetCVRPTWTemplate();

        CHECK(t.GetCitiesSize() == 101U);
        CHECK(t.GetVehicleCount() == 25);
        CHECK(t.GetCapacity() == e.capacity);
    }
}

TEST_CASE("decoder: random trees give sane, repeatable results on every instance", "[decoder][instances]")
{
    useCvrptwCatalog();
    gp::configureGPSampling(gp::GPSamplingSettings{});

    for (const char* file : { "C101.txt", "C201.txt", "R101.txt", "R201.txt", "RC101.txt", "RC201.txt" })
    {
        INFO(file);
        auto problem = std::unique_ptr<CCVRPTW>(CCVRPTWFactory::CreateCVRPTW(instancePath(file).c_str()));
        BNTGPCVRPTWDecoder decoder(*problem, plainParameters());

        const double lowerBound = 2.0 * problem->GetCVRPTWTemplate()->GetMaxDepotEdge();

        std::mt19937 rng(42);
        for (int i = 0; i < 25; ++i)
        {
            const gp::GPTree tree = gp::generateCvrptwInitialTree(rng, 5);

            const BNTGPEvaluation first = decoder.decodeAndEvaluate(tree);
            const BNTGPEvaluation second = decoder.decodeAndEvaluate(tree);

            REQUIRE(std::isfinite(first.makespan));
            REQUIRE(std::isfinite(first.cost));
            REQUIRE(first.makespan >= lowerBound - 1e-3);
            REQUIRE(first.cost >= 0.0);
            REQUIRE(first.fitness == first.normalizedMakespan + first.normalizedCost);

            REQUIRE(first.makespan == second.makespan);
            REQUIRE(first.cost == second.cost);
        }
    }
}
