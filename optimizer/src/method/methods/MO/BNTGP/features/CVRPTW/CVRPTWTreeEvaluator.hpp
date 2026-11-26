#pragma once

// Lower score = the candidate customer is picked first.
// evaluateTree() is the recursive reference; CompiledTree flattens a tree once per
// route build and gives bit-identical results.

#include "CVRPTWFeatures.hpp"
#include "../../gp/GPTree.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace bntgp_cvrptw::features
{
    inline double evaluateNode(
        const gp::GPTree& tree,
        const gp::NodeIndex index,
        const FeatureValues& values)
    {
        const gp::GPNode& node = tree.node(index);

        switch (node.kind)
        {
            case gp::NodeKind::CONST:
                return node.constant;

            case gp::NodeKind::FEATURE:
                return values[node.feature];

            case gp::NodeKind::UNARY:
            {
                const double a = evaluateNode(tree, node.left, values);

                switch (node.unaryOperation)
                {
                    case gp::UnaryOp::NEG: return -a;
                    case gp::UnaryOp::ABS: return std::fabs(a);
                }
                return a;
            }

            case gp::NodeKind::BINARY:
            {
                const double a = evaluateNode(tree, node.left, values);
                const double b = evaluateNode(tree, node.right, values);

                switch (node.binaryOperation)
                {
                    case gp::BinaryOp::ADD: return a + b;
                    case gp::BinaryOp::SUB: return a - b;
                    case gp::BinaryOp::MUL: return a * b;
                    case gp::BinaryOp::DIV: return b == 0.0 ? 0.0 : a / b;
                    case gp::BinaryOp::MIN: return std::min(a, b);
                    case gp::BinaryOp::MAX: return std::max(a, b);
                }
                return a;
            }
        }

        return 0.0;
    }

    [[nodiscard]]
    inline double evaluateTree(
        const gp::GPTree& tree,
        const FeatureValues& values)
    {
        return evaluateNode(tree, tree.rootIndex(), values);
    }

    class CompiledTree final
    {
    public:
        enum class Op : std::uint8_t
        {
            CONST,
            FEATURE,
            NEG,
            ABS,
            ADD,
            SUB,
            MUL,
            DIV,
            MIN,
            MAX
        };

        struct Instruction final
        {
            double constant{ 0.0 };
            gp::FeatureIndex feature{ 0U };
            Op op{ Op::CONST };
        };

        CompiledTree() = default;

        explicit CompiledTree(const gp::GPTree& tree)
        {
            compile(tree);
        }

        // Post-order program; iterative because tree depth is not bounded.
        void compile(const gp::GPTree& tree)
        {
            code_.clear();
            stackSize_ = 0U;

            if (tree.isEmpty())
            {
                // The recursive evaluator is undefined here.
                code_.push_back(Instruction{});
                stackSize_ = 1U;
                return;
            }

            code_.reserve(tree.nodeCount());

            // Right-first pre-order, reversed, gives left-to-right post-order.
            std::vector<gp::NodeIndex> pending;
            pending.reserve(64U);
            pending.push_back(tree.rootIndex());

            while (!pending.empty())
            {
                const gp::NodeIndex index = pending.back();
                pending.pop_back();

                const gp::GPNode& node = tree.node(index);

                Instruction instruction{};

                switch (node.kind)
                {
                    case gp::NodeKind::CONST:
                        instruction.op = Op::CONST;
                        instruction.constant = node.constant;
                        break;

                    case gp::NodeKind::FEATURE:
                        instruction.op = Op::FEATURE;
                        instruction.feature = node.feature;
                        break;

                    case gp::NodeKind::UNARY:
                        instruction.op =
                            node.unaryOperation == gp::UnaryOp::NEG
                            ? Op::NEG
                            : Op::ABS;
                        pending.push_back(node.left);
                        break;

                    case gp::NodeKind::BINARY:
                        switch (node.binaryOperation)
                        {
                            case gp::BinaryOp::ADD: instruction.op = Op::ADD; break;
                            case gp::BinaryOp::SUB: instruction.op = Op::SUB; break;
                            case gp::BinaryOp::MUL: instruction.op = Op::MUL; break;
                            case gp::BinaryOp::DIV: instruction.op = Op::DIV; break;
                            case gp::BinaryOp::MIN: instruction.op = Op::MIN; break;
                            case gp::BinaryOp::MAX: instruction.op = Op::MAX; break;
                        }
                        pending.push_back(node.left);
                        pending.push_back(node.right);
                        break;
                }

                code_.push_back(instruction);
            }

            std::reverse(code_.begin(), code_.end());

            std::size_t height = 0U;
            for (const Instruction& instruction : code_)
            {
                switch (instruction.op)
                {
                    case Op::CONST:
                    case Op::FEATURE:
                        ++height;
                        stackSize_ = std::max(stackSize_, height);
                        break;

                    case Op::NEG:
                    case Op::ABS:
                        break;

                    default:
                        --height;
                        break;
                }
            }
        }

        [[nodiscard]]
        std::size_t stackSize() const noexcept { return stackSize_; }

        [[nodiscard]]
        std::size_t instructionCount() const noexcept { return code_.size(); }

        // `stack` must hold at least stackSize() doubles.
        [[nodiscard]]
        double evaluate(
            const FeatureValues& values,
            double* const stack) const noexcept
        {
            const auto& featureValues = values.raw();
            double* top = stack;

            for (const Instruction& instruction : code_)
            {
                switch (instruction.op)
                {
                    case Op::CONST:
                        *top++ = instruction.constant;
                        break;

                    case Op::FEATURE:
                        *top++ = featureValues[instruction.feature];
                        break;

                    case Op::NEG:
                        top[-1] = -top[-1];
                        break;

                    case Op::ABS:
                        top[-1] = std::fabs(top[-1]);
                        break;

                    case Op::ADD:
                        top[-2] = top[-2] + top[-1];
                        --top;
                        break;

                    case Op::SUB:
                        top[-2] = top[-2] - top[-1];
                        --top;
                        break;

                    case Op::MUL:
                        top[-2] = top[-2] * top[-1];
                        --top;
                        break;

                    case Op::DIV:
                        top[-2] = top[-1] == 0.0 ? 0.0 : top[-2] / top[-1];
                        --top;
                        break;

                    case Op::MIN:
                        top[-2] = std::min(top[-2], top[-1]);
                        --top;
                        break;

                    case Op::MAX:
                        top[-2] = std::max(top[-2], top[-1]);
                        --top;
                        break;
                }
            }

            return top[-1];
        }

    private:
        std::vector<Instruction> code_{};
        std::size_t stackSize_{ 0U };
    };
}
