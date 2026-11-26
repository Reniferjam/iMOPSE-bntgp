#pragma once

// A terminal node stores a feature index; its meaning comes from the active feature catalog.

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace bntgp::gp
{
    using FeatureIndex = std::uint8_t;

    // Upper bound on the number of features of any problem (MS-RCPSP uses 30).
    inline constexpr std::size_t MaxFeatureCount = 32U;

    enum class NodeKind : std::uint8_t
    {
        CONST,
        FEATURE,
        UNARY,
        BINARY
    };

    enum class UnaryOp : std::uint8_t
    {
        NEG,
        ABS
    };

    enum class BinaryOp : std::uint8_t
    {
        ADD,
        SUB,
        MUL,
        DIV,
        MIN,
        MAX
    };

    using NodeIndex = std::int32_t;

    inline constexpr NodeIndex InvalidNodeIndex = -1;

    struct GPNode final
    {
        double constant{ 0.0 };

        NodeIndex left{ InvalidNodeIndex };
        NodeIndex right{ InvalidNodeIndex };

        FeatureIndex feature{ 0U };
        NodeKind kind{ NodeKind::CONST };
        UnaryOp unaryOperation{ UnaryOp::NEG };
        BinaryOp binaryOperation{ BinaryOp::ADD };
    };

    static_assert(
        std::is_trivially_copyable_v<GPNode>,
        "GPNode must remain trivially copyable.");

    static_assert(
        sizeof(GPNode) <= 32U,
        "GPNode unexpectedly occupies too much memory.");
}
