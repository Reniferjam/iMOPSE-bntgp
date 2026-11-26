
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "factories/problem/CVRPTW/CCVRPTWFactory.h"
#include "problem/problems/CVRPTW/CCVRPTW.h"
#include "problem/problems/CVRPTW/CCVRPTWSolution.h"

#include <memory>
#include <string>
#include <vector>

using Catch::Matchers::WithinAbs;

namespace
{
    constexpr double Tolerance = 0.01;

    std::unique_ptr<CCVRPTW> loadDemo5()
    {
        const std::string path = std::string(IMOPSE_CONFIG_DIR) + "/problems/CVRPTW/demo5.txt";
        return std::unique_ptr<CCVRPTW>(CCVRPTWFactory::CreateCVRPTW(path.c_str()));
    }

    struct Result
    {
        double distance;
        double delay;
        int routes;
        SCVRPTWObjectives objectives;
    };

    Result solve(CCVRPTW& problem, const std::vector<std::vector<int>>& routes)
    {
        CCVRPTWSolution solution(problem.GetCVRPTWTemplate());
        solution.BuildFromRoutes(routes);
        return { solution.GetTotalDistance(), solution.GetTotalDelay(), solution.GetVehiclesUsed(),
                 problem.GetObjectives(solution) };
    }
}

TEST_CASE("demo5: the instance loads as described", "[demo5]")
{
    auto problem = loadDemo5();
    const CCVRPTWTemplate& t = *problem->GetCVRPTWTemplate();

    CHECK(t.GetCitiesSize() == 6U);
    CHECK(t.GetVehicleCount() == 3);
    CHECK(t.GetCapacity() == 30);
    CHECK(t.GetDepotDueTime() == 80.0f);

    const auto& cities = t.GetCities();
    CHECK(cities[5].m_PosX == 17.0f);
    CHECK(cities[5].m_PosY == 8.0f);
    CHECK(cities[5].m_Demand == 15);
    CHECK(cities[5].m_ReadyTime == 15.0f);
    CHECK(cities[5].m_DueTime == 20.0f);
    CHECK(cities[5].m_ServiceTime == 3.0f);
}

TEST_CASE("demo5: the example solution from the figure (1,5,3) (4,2)", "[demo5]")
{
    auto problem = loadDemo5();
    const Result r = solve(*problem, { { 1, 5, 3 }, { 4, 2 } });

    CHECK(r.routes == 2);
    CHECK_THAT(r.distance, WithinAbs(72.80, Tolerance));
    CHECK_THAT(r.delay, WithinAbs(17.65, Tolerance));

    CHECK_THAT(static_cast<double>(r.objectives.distance), WithinAbs(72.80, Tolerance));
    CHECK_THAT(static_cast<double>(r.objectives.delay), WithinAbs(17.65, Tolerance));
}

TEST_CASE("demo5: per-customer times shown in the figure", "[demo5]")
{
    auto problem = loadDemo5();
    CCVRPTWSolution solution(problem->GetCVRPTWTemplate());

    solution.StartRoute();
    CHECK_THAT(static_cast<double>(solution.ArrivalTime(4)), WithinAbs(12.04, Tolerance));
    CHECK_THAT(static_cast<double>(solution.WaitingTime(4)), WithinAbs(7.96, Tolerance));
    CHECK_THAT(static_cast<double>(solution.Delay(4)), WithinAbs(0.0, Tolerance));
    REQUIRE(solution.Serve(4));

    CHECK_THAT(static_cast<double>(solution.ArrivalTime(2)), WithinAbs(33.05, Tolerance));
    CHECK_THAT(static_cast<double>(solution.Delay(2)), WithinAbs(13.05, Tolerance));
}

TEST_CASE("demo5: other solutions used in the text", "[demo5]")
{
    auto problem = loadDemo5();

    SECTION("short routes, much lateness: (1,5) (4,2,3)")
    {
        const Result r = solve(*problem, { { 1, 5 }, { 4, 2, 3 } });
        CHECK_THAT(r.distance, WithinAbs(66.07, Tolerance));
        CHECK_THAT(r.delay, WithinAbs(18.80, Tolerance));
    }

    SECTION("no lateness with three routes: (1,4) (2,3) (5)")
    {
        const Result r = solve(*problem, { { 1, 4 }, { 2, 3 }, { 5 } });
        CHECK(r.routes == 3);
        CHECK_THAT(r.distance, WithinAbs(74.88, Tolerance));
        CHECK_THAT(r.delay, WithinAbs(0.0, Tolerance));
        CHECK_THAT(static_cast<double>(r.objectives.distance), WithinAbs(74.88, Tolerance));
    }

    SECTION("four routes exceed the fleet of 3: +1000 in both objectives")
    {
        const Result r = solve(*problem, { { 1 }, { 2 }, { 3, 5 }, { 4 } });
        CHECK(r.routes == 4);
        CHECK_THAT(r.distance, WithinAbs(86.73, Tolerance));
        CHECK_THAT(r.delay, WithinAbs(18.05, Tolerance));
        CHECK_THAT(static_cast<double>(r.objectives.distance), WithinAbs(1086.73, Tolerance));
        CHECK_THAT(static_cast<double>(r.objectives.delay), WithinAbs(1018.05, Tolerance));
    }
}
