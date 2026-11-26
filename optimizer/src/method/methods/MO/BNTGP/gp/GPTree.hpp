#pragma once

#include "GPTypes.hpp"

#include <cassert>
#include <cstddef>
#include <vector>

namespace bntgp::gp
{
    class GPTree final
    {
    public:
        using NodeContainer = std::vector<GPNode>;

        GPTree() = default;

        GPTree(
            NodeContainer nodes,
            NodeIndex rootIndex
        ) noexcept;

        // Defined inline: hot path of tree evaluation.
        [[nodiscard]]
        bool isEmpty() const noexcept
        {
            return rootIndex_ == InvalidNodeIndex || nodes_.empty();
        }

        [[nodiscard]]
        bool contains(NodeIndex index) const noexcept
        {
            return index >= 0 &&
                static_cast<std::size_t>(index) < nodes_.size();
        }

        [[nodiscard]]
        NodeIndex rootIndex() const noexcept
        {
            return rootIndex_;
        }

        [[nodiscard]]
        std::size_t nodeCount() const noexcept
        {
            return nodes_.size();
        }

        [[nodiscard]]
        const GPNode& node(NodeIndex index) const noexcept
        {
            assert(contains(index));

            return nodes_[static_cast<std::size_t>(index)];
        }

        [[nodiscard]]
        GPNode& node(NodeIndex index) noexcept
        {
            assert(contains(index));

            return nodes_[static_cast<std::size_t>(index)];
        }

        [[nodiscard]]
        const NodeContainer& nodes() const noexcept
        {
            return nodes_;
        }

        void reserve(std::size_t capacity);

        [[nodiscard]]
        NodeIndex appendNode(const GPNode& node);

        void setRoot(NodeIndex index) noexcept;

        void replaceStorage(
            NodeContainer nodes,
            NodeIndex rootIndex
        ) noexcept;

        void clear() noexcept;

        [[nodiscard]]
        bool hasAnyFeature() const noexcept;

        [[nodiscard]]
        std::size_t depth() const noexcept;

        [[nodiscard]]
        bool isStructurallySound() const;

    private:
        [[nodiscard]]
        std::size_t depthFrom(NodeIndex index) const noexcept;

        NodeContainer nodes_{};
        NodeIndex rootIndex_{ InvalidNodeIndex };
    };
}