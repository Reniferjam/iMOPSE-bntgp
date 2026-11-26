#pragma once
#include "FeatureCatalogRuntime.hpp"
#include "GPTree.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>

// Feature mask and sampling; the features come from the active problem's catalog.
namespace bntgp::gp {
    [[nodiscard]] inline GPFeatureMask allFeaturesMask(const RuntimeFeatureCatalog& catalog) {
        GPFeatureMask mask{};
        for (std::size_t i = 0; i < catalog.count; ++i) mask[i] = true;
        return mask;
    }
    [[nodiscard]] inline GPFeatureMask allGPFeatures() {
        GPFeatureMask mask{}; mask.fill(true); return mask;
    }
    [[nodiscard]] inline std::string normalizedFeatureName(std::string value) {
        std::string result;
        for (unsigned char c : value) {
            if (!std::isspace(c) && c != '-') result.push_back(static_cast<char>(std::toupper(c)));
        }
        return result;
    }
    [[nodiscard]] inline FeatureIndex featureFromName(const std::string& name) {
        const RuntimeFeatureCatalog& catalog = activeFeatureCatalog();
        const std::string canonical = normalizedFeatureName(name);
        for (std::size_t i = 0; i < catalog.count; ++i) {
            if (canonical == catalog.names[i] || canonical == catalog.shortNames[i])
                return static_cast<FeatureIndex>(i);
        }
        throw std::invalid_argument("BNTGP: unknown GP feature: " + name);
    }
    inline void applyFeatureList(GPFeatureMask& mask, const std::string& names, bool enabled) {
        std::size_t pos = 0;
        while (pos < names.size()) {
            std::size_t end = names.find(',', pos);
            if (end == std::string::npos) end = names.size();
            std::string name = names.substr(pos, end - pos);
            if (!normalizedFeatureName(name).empty()) mask[featureFromName(name)] = enabled;
            pos = end + 1;
        }
        const auto activeEnd = mask.begin() + static_cast<std::ptrdiff_t>(activeFeatureCatalog().count);
        if (std::none_of(mask.begin(), activeEnd, [](bool active){return active;}))
            throw std::invalid_argument("BNTGP: at least one GP feature must be enabled");
    }
    struct ActiveGPFeatures {
        std::array<FeatureIndex, MaxFeatureCount> ordered{};
        std::size_t count{0};
        constexpr ActiveGPFeatures() noexcept = default;
        void set(const GPFeatureMask& mask) {
            const RuntimeFeatureCatalog& catalog = activeFeatureCatalog();
            count = 0;
            for (std::size_t i = 0; i < catalog.count; ++i) {
                const FeatureIndex feature = catalog.samplingOrder[i];
                if (mask[feature]) ordered[count++] = feature;
            }
            if (count == 0) throw std::invalid_argument("BNTGP: feature mask is empty");
        }
    };
    inline thread_local ActiveGPFeatures CurrentGPFeatures{};
    inline void configureGPFeatures(const GPFeatureMask& mask) {CurrentGPFeatures.set(mask);}
    // Selects the problem's catalog first. Call at the start of every run.
    inline void configureGPFeatures(const RuntimeFeatureCatalog& catalog, const GPFeatureMask& mask) {
        setActiveFeatureCatalog(catalog);
        CurrentGPFeatures.set(mask);
    }
    [[nodiscard]] inline FeatureIndex sampleActiveGPFeature(std::mt19937& randomEngine) {
        std::uniform_int_distribution<int> distribution(0, static_cast<int>(CurrentGPFeatures.count) - 1);
        return CurrentGPFeatures.ordered[static_cast<std::size_t>(distribution(randomEngine))];
    }
    [[nodiscard]] inline bool treeRespectsFeatureMask(const GPTree& tree, const GPFeatureMask& mask) {
        const std::size_t activeCount = activeFeatureCatalog().count;
        for (std::size_t i = 0; i < tree.nodeCount(); ++i) {
            const GPNode& n = tree.node(static_cast<NodeIndex>(i));
            if (n.kind == NodeKind::FEATURE &&
                (static_cast<std::size_t>(n.feature) >= activeCount || !mask[n.feature]))
                return false;
        }
        return true;
    }
}
