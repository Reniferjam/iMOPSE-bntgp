#pragma once

#include "method/methods/MO/BNTGP/features/CVRPTW/CVRPTWFeatures.hpp"
#include "method/methods/MO/BNTGP/gp/GPFeatureMask.hpp"
#include "method/methods/MO/BNTGP/gp/GPTree.hpp"

#include <random>

namespace testutil
{
    namespace gp = ::bntgp::gp;
    namespace cv = ::bntgp_cvrptw::features;

    inline void useCvrptwCatalog()
    {
        gp::setActiveFeatureCatalog(cv::catalog());
        gp::configureGPFeatures(cv::catalog(), gp::allFeaturesMask(cv::catalog()));
    }

    inline gp::NodeIndex constant(gp::GPTree& t, const double value)
    {
        gp::GPNode n{};
        n.kind = gp::NodeKind::CONST;
        n.constant = value;
        return t.appendNode(n);
    }

    inline gp::NodeIndex feature(gp::GPTree& t, const cv::FeatureId id)
    {
        gp::GPNode n{};
        n.kind = gp::NodeKind::FEATURE;
        n.feature = cv::toIndex(id);
        return t.appendNode(n);
    }

    inline gp::NodeIndex binary(
        gp::GPTree& t, const gp::BinaryOp op, const gp::NodeIndex l, const gp::NodeIndex r)
    {
        gp::GPNode n{};
        n.kind = gp::NodeKind::BINARY;
        n.binaryOperation = op;
        n.left = l;
        n.right = r;
        return t.appendNode(n);
    }

    inline gp::NodeIndex unary(gp::GPTree& t, const gp::UnaryOp op, const gp::NodeIndex c)
    {
        gp::GPNode n{};
        n.kind = gp::NodeKind::UNARY;
        n.unaryOperation = op;
        n.left = c;
        return t.appendNode(n);
    }

    inline gp::GPTree chain(const int levels)
    {
        gp::GPTree t;
        gp::NodeIndex current = feature(t, cv::FeatureId::DISTANCE);
        for (int i = 0; i < levels; ++i)
        {
            const gp::NodeIndex leaf = feature(t, cv::FeatureId::DEMAND);
            current = binary(t, gp::BinaryOp::ADD, current, leaf);
        }
        t.setRoot(current);
        return t;
    }
}
