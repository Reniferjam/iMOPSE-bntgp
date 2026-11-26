#pragma once

// MS-RCPSP feature set for the shared GP engine: names, the "R23" subset and the runtime catalog.
// Select it with gp::setActiveFeatureCatalog(gp::msrcpspRuntimeCatalog()) before reading the config.

#include "FeatureCatalog.hpp"
#include "../../gp/FeatureCatalogRuntime.hpp"

#include <array>
#include <cstddef>
#include <string_view>

namespace bntgp::gp
{
    inline constexpr std::array<std::string_view, FeatureCount> GPFeatureNames{
        "DURATION", "REQ_LEVEL", "AVAIL_SKILL", "CRITLEN", "SLACK", "DESC_COUNT",
        "TASK_RELEASE_PRESSURE", "TASK_CRITICAL_PRESSURE", "AVAIL_GAP",
        "CHEAPEST_COST_NOW", "COST_PER_SKILL_NOW", "TASK_RES_COUNT", "AVG_RES_COST",
        "UNSCHED_TASKS", "MIN_FEASIBLE_COST_NOW", "COST_REGRET_NOW", "RES_WAGE",
        "RES_SKILL_LEVEL", "RES_IDLE_TIME", "RES_CAN_START_NOW", "RES_UTILIZATION",
        "RES_WAGE_PER_LEVEL", "RES_ASSIGN_COST", "RES_ASSIGN_PREMIUM_ALL",
        "RES_RESERVE_PRESSURE", "RES_FAMILY_MISMATCH", "RES_FUTURE_BRANCH_FIT",
        "RES_BOTTLENECK_PRESERVATION", "RES_SPECIALIST_MISUSE", "RES_RELATIVE_WAGE"
    };

    // Every feature except the seven below.
    [[nodiscard]]
    inline GPFeatureMask r23GPFeatures()
    {
        GPFeatureMask mask{};

        for (std::size_t i = 0U; i < FeatureCount; ++i)
        {
            mask[i] = true;
        }

        for (const auto feature : {FeatureId::REQ_LEVEL, FeatureId::COST_PER_SKILL_NOW,
                 FeatureId::TASK_RES_COUNT, FeatureId::MIN_FEASIBLE_COST_NOW,
                 FeatureId::COST_REGRET_NOW, FeatureId::RES_RESERVE_PRESSURE,
                 FeatureId::RES_FUTURE_BRANCH_FIT})
        {
            mask[toFeatureIndex(feature)] = false;
        }

        return mask;
    }

    [[nodiscard]]
    inline const RuntimeFeatureCatalog& msrcpspRuntimeCatalog()
    {
        static const RuntimeFeatureCatalog catalog = []
        {
            RuntimeFeatureCatalog c{};
            c.count = FeatureCount;

            for (std::size_t i = 0U; i < FeatureCount; ++i)
            {
                c.names[i] = GPFeatureNames[i];
                c.shortNames[i] = featureShortName(static_cast<FeatureId>(i));
                c.samplingOrder[i] = static_cast<FeatureIndex>(
                    toFeatureIndex(FeatureSamplingOrder[i]));
            }

            c.namedSets[0] = NamedFeatureSet{ "R23", r23GPFeatures() };
            c.namedSetCount = 1U;

            return c;
        }();

        return catalog;
    }
}
