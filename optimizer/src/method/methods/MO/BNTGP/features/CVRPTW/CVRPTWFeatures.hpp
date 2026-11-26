#pragma once

// CVRPTW candidate-customer features. Select catalog() with
// gp::setActiveFeatureCatalog() at the start of every run.

#include "../../gp/FeatureCatalogRuntime.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>

namespace bntgp_cvrptw::features
{
    namespace gp = ::bntgp::gp;

    // All features are normalized by the decoder.
    enum class FeatureId : std::uint8_t
    {
        DEMAND,                // demand / capacity
        DISTANCE,              // d(current, customer) / max edge
        REMAINING_CAPACITY,    // remaining capacity / capacity
        DISTANCE_FROM_DEPOT,   // d(depot, customer) / max edge
        CUSTOMERS_LEFT,        // unserved customers / (customers + depot)
        VEHICLES_LEFT,         // (fleet - routes closed) / fleet (can be negative)

        REF_CENTER_DISTANCE,   // distance to the centre of the bounding box
        REF_Q1_DISTANCE,       // centre of the (min x, min y) quadrant
        REF_Q2_DISTANCE,       // ... (min x, max y)
        REF_Q3_DISTANCE,       // ... (max x, max y)
        REF_Q4_DISTANCE,       // ... (max x, min y)

        CURRENT_TIME,          // current vehicle time / max due time
        TRAVEL_TIME,           // d(current, customer) / max due time
        WAITING_TIME,          // max(0, ready - arrival) / max due time
        DELAY,                 // max(0, arrival - due) / max due time

        COUNT
    };

    inline constexpr std::size_t FeatureCount =
        static_cast<std::size_t>(FeatureId::COUNT);

    static_assert(
        FeatureCount <= gp::MaxFeatureCount,
        "CVRPTW needs more features than the shared engine supports.");

    [[nodiscard]]
    constexpr gp::FeatureIndex toIndex(const FeatureId feature) noexcept
    {
        return static_cast<gp::FeatureIndex>(feature);
    }

    namespace detail
    {
        inline constexpr std::array<std::string_view, FeatureCount> Names{
            "DEMAND", "DISTANCE", "REMAINING_CAPACITY", "DISTANCE_FROM_DEPOT",
            "CUSTOMERS_LEFT", "VEHICLES_LEFT", "REF_CENTER_DISTANCE", "REF_Q1_DISTANCE",
            "REF_Q2_DISTANCE", "REF_Q3_DISTANCE", "REF_Q4_DISTANCE", "CURRENT_TIME",
            "TRAVEL_TIME", "WAITING_TIME", "DELAY"
        };

        inline constexpr std::array<std::string_view, FeatureCount> ShortNames{
            "DEM", "DIST", "REM_CAP", "D_DEPOT",
            "CUST_LEFT", "VEH_LEFT", "REF_C", "REF_Q1",
            "REF_Q2", "REF_Q3", "REF_Q4", "T_NOW",
            "TRAVEL", "WAIT", "DELAY"
        };
    }

    // Sampling order == enum order; every feature enabled by default.
    [[nodiscard]]
    inline const gp::RuntimeFeatureCatalog& catalog()
    {
        static const gp::RuntimeFeatureCatalog instance = []
        {
            gp::RuntimeFeatureCatalog c{};
            c.count = FeatureCount;

            for (std::size_t i = 0U; i < FeatureCount; ++i)
            {
                c.names[i] = detail::Names[i];
                c.shortNames[i] = detail::ShortNames[i];
                c.samplingOrder[i] = static_cast<gp::FeatureIndex>(i);
            }

            return c;
        }();

        return instance;
    }

    class FeatureValues final
    {
    public:
        using Storage = std::array<double, FeatureCount>;

        FeatureValues() noexcept { reset(); }

        void reset() noexcept { values_.fill(0.0); }

        [[nodiscard]]
        double operator[](const FeatureId feature) const noexcept
        {
            return (*this)[toIndex(feature)];
        }

        double& operator[](const FeatureId feature) noexcept
        {
            return (*this)[toIndex(feature)];
        }

        [[nodiscard]]
        double operator[](const gp::FeatureIndex index) const noexcept
        {
            assert(index < FeatureCount);
            return values_[index];
        }

        double& operator[](const gp::FeatureIndex index) noexcept
        {
            assert(index < FeatureCount);
            return values_[index];
        }

        [[nodiscard]]
        const Storage& raw() const noexcept { return values_; }

    private:
        Storage values_{};
    };

    static_assert(
        std::is_trivially_copyable_v<FeatureValues>,
        "FeatureValues must remain trivially copyable.");
}