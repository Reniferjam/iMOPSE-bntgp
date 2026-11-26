#pragma once

// Sampling of constants; per-thread settings configured by the engine at the start of a run.
// DEFAULT: uniform in [-1, 1] (mutation: Gaussian, sigma 1, kept inside [-1, 1]).
// CVRPTW: N(centre, sigma) clamped to [min, max] and rounded to 0.001.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>

namespace bntgp::gp
{
    enum class ConstantStyle : std::uint8_t
    {
        DEFAULT,
        CVRPTW
    };

    struct GPSamplingSettings final
    {
        ConstantStyle constantStyle{ ConstantStyle::DEFAULT };

        // Used by ConstantStyle::CVRPTW only; DEFAULT keeps its fixed [-1, 1].
        double constantMinimum{ -1.0 };
        double constantMaximum{ 1.0 };
        double constantSigma{ 1.0 };

        // Chance that a node cut by depth pruning becomes a feature leaf (else a constant).
        double pruneLeafFeatureProbability{ 0.90 };
    };

    inline thread_local GPSamplingSettings CurrentGPSampling{};

    inline void configureGPSampling(const GPSamplingSettings& settings)
    {
        CurrentGPSampling = settings;
    }

    [[nodiscard]]
    inline const GPSamplingSettings& activeGPSampling() noexcept
    {
        return CurrentGPSampling;
    }

    [[nodiscard]]
    inline double sampleCvrptwGaussianConstant(
        const double centre,
        std::mt19937& randomEngine)
    {
        const GPSamplingSettings& settings = CurrentGPSampling;

        std::normal_distribution<double> normal(
            centre,
            settings.constantSigma);

        const double clamped = std::min(
            std::max(normal(randomEngine), settings.constantMinimum),
            settings.constantMaximum);

        return std::round(clamped * 1000.0) * 0.001;
    }

    [[nodiscard]]
    inline double sampleCvrptwNewConstant(std::mt19937& randomEngine)
    {
        const GPSamplingSettings& settings = CurrentGPSampling;

        return sampleCvrptwGaussianConstant(
            (settings.constantMinimum + settings.constantMaximum) / 2.0,
            randomEngine);
    }
}
