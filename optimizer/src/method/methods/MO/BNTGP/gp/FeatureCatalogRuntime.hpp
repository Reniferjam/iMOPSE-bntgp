#pragma once

// Per-problem feature catalog; select it with setActiveFeatureCatalog() before reading the configuration.

#include "GPTypes.hpp"

#include <array>
#include <cstddef>
#include <stdexcept>
#include <string_view>

namespace bntgp::gp
{
    using GPFeatureMask = std::array<bool, MaxFeatureCount>;

    struct NamedFeatureSet final
    {
        std::string_view name{};
        GPFeatureMask mask{};
    };

    struct RuntimeFeatureCatalog final
    {
        std::size_t count{ 0U };                                       // <= MaxFeatureCount

        std::array<std::string_view, MaxFeatureCount> names{};         // by index
        std::array<std::string_view, MaxFeatureCount> shortNames{};    // by index

        // Sampling order is part of the RNG stream: changing it changes results.
        std::array<FeatureIndex, MaxFeatureCount> samplingOrder{};

        std::array<NamedFeatureSet, 4U> namedSets{};
        std::size_t namedSetCount{ 0U };
    };

    // Constant-initialised so no TLS init function is generated (MinGW).
    inline thread_local const RuntimeFeatureCatalog* ActiveFeatureCatalogPtr{ nullptr };

    [[nodiscard]]
    inline const RuntimeFeatureCatalog& activeFeatureCatalog()
    {
        if (ActiveFeatureCatalogPtr == nullptr)
        {
            throw std::logic_error(
                "BNTGP: no feature catalog selected "
                "(call gp::setActiveFeatureCatalog first).");
        }

        return *ActiveFeatureCatalogPtr;
    }

    // The catalog object must outlive its use (use a function-local static).
    inline void setActiveFeatureCatalog(const RuntimeFeatureCatalog& catalog)
    {
        ActiveFeatureCatalogPtr = &catalog;
    }

    [[nodiscard]]
    inline std::string_view featureShortName(const FeatureIndex feature)
    {
        const RuntimeFeatureCatalog& catalog = activeFeatureCatalog();

        return static_cast<std::size_t>(feature) < catalog.count
            ? catalog.shortNames[feature]
            : std::string_view{ "UNKNOWN" };
    }
}
