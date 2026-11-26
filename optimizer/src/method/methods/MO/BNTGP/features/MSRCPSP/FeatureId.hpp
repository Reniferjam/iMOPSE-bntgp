#pragma once

// MS-RCPSP feature ids (task features first, then resource features).
// Moved out of gp/GPTypes.hpp: the shared GP node only stores a plain index.
// The enum keeps its name and namespace, so MS-RCPSP code is unchanged.

#include <cstddef>
#include <cstdint>

namespace bntgp::gp
{
    enum class FeatureId : std::uint8_t
    {
        DURATION,
        REQ_LEVEL,
        AVAIL_SKILL,
        CRITLEN,
        SLACK,
        DESC_COUNT,
        TASK_RELEASE_PRESSURE,
        TASK_CRITICAL_PRESSURE,
        AVAIL_GAP,
        CHEAPEST_COST_NOW,
        COST_PER_SKILL_NOW,
        TASK_RES_COUNT,
        AVG_RES_COST,
        UNSCHED_TASKS,
        MIN_FEASIBLE_COST_NOW,
        COST_REGRET_NOW,

        RES_WAGE,
        RES_SKILL_LEVEL,
        RES_IDLE_TIME,
        RES_CAN_START_NOW,
        RES_UTILIZATION,
        RES_WAGE_PER_LEVEL,
        RES_ASSIGN_COST,
        RES_ASSIGN_PREMIUM_ALL,
        RES_RESERVE_PRESSURE,
        RES_FAMILY_MISMATCH,
        RES_FUTURE_BRANCH_FIT,
        RES_BOTTLENECK_PRESERVATION,
        RES_SPECIALIST_MISUSE,
        RES_RELATIVE_WAGE,

        COUNT
    };

    inline constexpr std::size_t FeatureCount =
        static_cast<std::size_t>(FeatureId::COUNT);
}
