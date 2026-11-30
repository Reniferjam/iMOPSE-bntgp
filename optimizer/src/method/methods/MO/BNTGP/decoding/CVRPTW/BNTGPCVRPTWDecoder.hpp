#pragma once

#include "../IBNTGPDecoder.hpp"
#include "../../config/BNTGPParameters.hpp"

#include "problem/problems/CVRPTW/CCVRPTW.h"
#include "problem/problems/CVRPTW/CCVRPTWTemplate.h"

#include <array>
#include <cstddef>
#include <vector>

namespace bntgp_cvrptw::decoding::cvrptw
{
    namespace gp = ::bntgp::gp;
    using ::bntgp::BNTGPEvaluation;
    using ::bntgp::IBNTGPDecoder;
    using ::bntgp::TreeParameters;

    class BNTGPCVRPTWDecoder final : public IBNTGPDecoder
    {
    public:
        BNTGPCVRPTWDecoder(
            ::CCVRPTW& problem,
            TreeParameters treeParameters);

        [[nodiscard]]
        BNTGPEvaluation decodeAndEvaluate(
            const gp::GPTree& tree) override;

    private:
        [[nodiscard]]
        std::vector<std::vector<int>> buildRoutes(
            const gp::GPTree& tree) const;

        ::CCVRPTW& problem_;
        const ::CCVRPTWTemplate& tpl_;
        TreeParameters treeParameters_;

        std::size_t nodeCount_{ 0 };      // customers + depot
        int maxVehicles_{ 1 };
        int capacity_{ 1 };

        // normalization constants
        double distanceConst_{ 1.0 };     // 1 / max edge
        double timeConst_{ 1.0 };         // 1 / max due time
        double demandConst_{ 1.0 };       // 1 / capacity
        double clientsConst_{ 1.0 };      // 1 / (customers + depot)
        double vehiclesConst_{ 1.0 };     // 1 / fleet size

        // distances from every node to 5 reference points: centre, q1, q2, q3, q4
        std::array<std::vector<double>, 5> referenceDistances_{};

        // Normalized features that depend only on the customer; computed once.
        struct StaticCandidateFeatures final
        {
            double demand{ 0.0 };
            double distanceFromDepot{ 0.0 };
            std::array<double, 5> reference{};   // centre, q1, q2, q3, q4
        };
        std::vector<StaticCandidateFeatures> staticFeatures_{};

        struct NodeTimes final
        {
            double ready{ 0.0 };
            double due{ 0.0 };
            double service{ 0.0 };
        };
        std::vector<NodeTimes> nodeTimes_{};   // time window and service time per node
        double depotReady_{ 0.0 };

        // objective ranges used for normalization
        double minDistance_{ 0.0 };
        double maxDistance_{ 1.0 };
        double minDelay_{ 0.0 };
        double maxDelay_{ 1.0 };
    };
}