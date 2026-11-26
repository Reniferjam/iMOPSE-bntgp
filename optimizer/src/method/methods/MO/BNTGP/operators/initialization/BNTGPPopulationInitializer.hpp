#pragma once

#include "../../config/BNTGPParameters.hpp"
#include "../../core/BNTGPIndividual.hpp"

#include <cstddef>
#include <random>
#include <vector>

namespace bntgp
{
    class BNTGPIndividualEvaluator;

    void initializeBNTGPPopulation(
        std::vector<BNTGPIndividual>& population,
        std::size_t populationSize,
        int maximumTreeDepth,
        std::mt19937& randomEngine,
        BNTGPIndividualEvaluator& evaluator,
        BNTGPIndividualId& nextIndividualId,
        int minimumTreeDepth = 0,  // edges; 0 = original generator
        InitialTreeGenerator generator = InitialTreeGenerator::DEFAULT
    );
}
