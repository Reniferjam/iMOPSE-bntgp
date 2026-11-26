#include <catch2/catch_test_macros.hpp>

#include "TreeBuilders.hpp"
#include "method/methods/MO/BNTGP/archive/BNTGPArchive.hpp"
#include "method/methods/MO/BNTGP/archive/BNTGPArchiveUpdateTrace.hpp"
#include "method/methods/MO/BNTGP/operators/selection/BNTGPGapSelection.hpp"

#include <algorithm>
#include <set>
#include <vector>

using namespace testutil;
using namespace bntgp;

namespace
{
    BNTGPIndividual make(const BNTGPIndividualId id, const double makespan, const double cost)
    {
        BNTGPIndividual individual{ chain(1) };
        individual.setId(id);

        BNTGPEvaluation e;
        e.normalizedMakespan = makespan;
        e.normalizedCost = cost;
        e.makespan = makespan;
        e.cost = cost;
        individual.setEvaluation(e);
        return individual;
    }

    std::vector<double> makespans(const BNTGPArchive& archive)
    {
        std::vector<double> result;
        for (const auto& entry : archive.entries())
        {
            result.push_back(entry.individual().evaluation().normalizedMakespan);
        }
        return result;
    }

    BNTGPArchive archiveOf(const std::vector<BNTGPIndividual>& individuals)
    {
        BNTGPArchive archive;
        archive.updateWithCandidates(individuals);
        return archive;
    }
}

TEST_CASE("archive: non-dominated candidates are kept in makespan order", "[archive]")
{
    const auto archive = archiveOf({
        make(1, 0.7, 0.1), make(2, 0.1, 0.9), make(3, 0.4, 0.4)
    });

    REQUIRE(archive.size() == 3U);
    CHECK(makespans(archive) == std::vector<double>{ 0.1, 0.4, 0.7 });
}

TEST_CASE("archive: dominated and duplicate candidates are rejected", "[archive]")
{
    BNTGPArchive archive;
    archive.updateWithCandidates({ make(1, 0.2, 0.2) });

    BNTGPArchiveUpdateTrace trace;
    archive.updateWithCandidates({ make(2, 0.5, 0.5), make(3, 0.2, 0.2) }, &trace);

    CHECK(archive.size() == 1U);
    CHECK(archive.entryAt(0).individual().id() == 1U);
    REQUIRE(trace.candidateStatuses.size() == 2U);
    CHECK(trace.candidateStatuses[0] == BNTGPArchiveCandidateStatus::RejectedDominated);
    CHECK(trace.candidateStatuses[1] == BNTGPArchiveCandidateStatus::RejectedDuplicate);
}

TEST_CASE("archive: a dominating candidate removes the archived ones", "[archive]")
{
    BNTGPArchive archive;
    archive.updateWithCandidates({ make(1, 0.5, 0.5), make(2, 0.3, 0.8) });

    archive.updateWithCandidates({ make(3, 0.2, 0.4) });

    REQUIRE(archive.size() == 1U);
    CHECK(archive.entryAt(0).individual().id() == 3U);
}

TEST_CASE("archive: dominance inside one batch is resolved", "[archive]")
{
    const auto archive = archiveOf({
        make(1, 0.6, 0.6), make(2, 0.3, 0.3), make(3, 0.1, 0.9)
    });

    REQUIRE(archive.size() == 2U);
    CHECK(archive.entryAt(0).individual().id() == 3U);
    CHECK(archive.entryAt(1).individual().id() == 2U);
}

TEST_CASE("archive: no member dominates another after random updates", "[archive][property]")
{
    std::mt19937 rng(7);
    std::uniform_real_distribution<double> u(0.0, 1.0);
    BNTGPArchive archive;
    BNTGPIndividualId id = 1;

    for (int round = 0; round < 200; ++round)
    {
        std::vector<BNTGPIndividual> batch;
        for (int i = 0; i < 10; ++i)
        {
            batch.push_back(make(id++, u(rng), u(rng)));
        }
        archive.updateWithCandidates(batch);

        const auto& entries = archive.entries();
        for (std::size_t i = 0; i < entries.size(); ++i)
        {
            if (i > 0)
            {
                REQUIRE(entries[i - 1].individual().evaluation().normalizedMakespan
                        <= entries[i].individual().evaluation().normalizedMakespan);
                REQUIRE(entries[i - 1].individual().evaluation().normalizedCost
                        > entries[i].individual().evaluation().normalizedCost);
            }
            for (std::size_t j = 0; j < entries.size(); ++j)
            {
                if (i != j)
                {
                    REQUIRE_FALSE(isDominatedBy(entries[i].individual().evaluation(),
                                                entries[j].individual().evaluation()));
                }
            }
        }
    }
}

TEST_CASE("gap selection: an empty archive yields no pairs", "[selection]")
{
    BNTGPArchive archive;
    BNTGPGapSelection selection(4);
    std::mt19937 rng(1);

    CHECK(selection.select(archive, 50, rng).empty());
}

TEST_CASE("gap selection: an archive of one still yields a full set of pairs", "[selection][regression]")
{
    auto archive = archiveOf({ make(1, 0.5, 0.5) });
    BNTGPGapSelection selection(4);
    std::mt19937 rng(1);

    const auto& pairs = selection.select(archive, 50, rng);

    REQUIRE(pairs.size() == 25U);
    for (const auto& pair : pairs)
    {
        CHECK(pair.firstIndex == 0U);
        CHECK(pair.secondIndex == 0U);
    }

    CHECK(selection.select(archive, 51, rng).size() == 26U);
}

TEST_CASE("gap selection: pairs are valid, distinct and counted", "[selection]")
{
    auto archive = archiveOf({
        make(1, 0.0, 1.0), make(2, 0.2, 0.7), make(3, 0.5, 0.5), make(4, 0.7, 0.2), make(5, 1.0, 0.0)
    });
    BNTGPGapSelection selection(4);
    std::mt19937 rng(2);

    for (int round = 0; round < 100; ++round)
    {
        const auto& pairs = selection.select(archive, 50, rng);
        REQUIRE(pairs.size() == 25U);
        for (const auto& pair : pairs)
        {
            REQUIRE(pair.firstIndex < archive.size());
            REQUIRE(pair.secondIndex < archive.size());
            REQUIRE(pair.firstIndex != pair.secondIndex);
        }
    }

    std::size_t total = 0;
    for (const auto& entry : archive.entries()) total += entry.selectionCount();
    CHECK(total == 100U * 25U * 2U);
}

TEST_CASE("gap selection: the extreme solutions are preferred at first", "[selection]")
{
    auto archive = archiveOf({
        make(1, 0.0, 1.0), make(2, 0.25, 0.75), make(3, 0.5, 0.5), make(4, 0.75, 0.25), make(5, 1.0, 0.0)
    });
    BNTGPGapSelection selection(8);
    std::mt19937 rng(3);

    const auto& pairs = selection.select(archive, 200, rng);

    std::size_t extremeFirst = 0;
    for (const auto& pair : pairs)
    {
        if (pair.firstIndex == 0U || pair.firstIndex == 4U) ++extremeFirst;
    }
    CHECK(extremeFirst > pairs.size() * 3 / 4);
}

TEST_CASE("gap selection: the same seed gives the same pairs", "[selection]")
{
    const std::vector<BNTGPIndividual> individuals{
        make(1, 0.0, 1.0), make(2, 0.3, 0.6), make(3, 0.6, 0.3), make(4, 1.0, 0.0)
    };

    auto first = archiveOf(individuals);
    auto second = archiveOf(individuals);
    BNTGPGapSelection a(4), b(4);
    std::mt19937 r1(11), r2(11);

    const auto pa = a.select(first, 20, r1);
    const auto pb = b.select(second, 20, r2);

    REQUIRE(pa.size() == pb.size());
    for (std::size_t i = 0; i < pa.size(); ++i)
    {
        CHECK(pa[i].firstIndex == pb[i].firstIndex);
        CHECK(pa[i].secondIndex == pb[i].secondIndex);
    }
}
