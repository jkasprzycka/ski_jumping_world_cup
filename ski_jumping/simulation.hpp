#pragma once

#include "models.hpp"

#include <cstdint>
#include <random>
#include <vector>

namespace ski_jumping
{

struct SimulationConfig
{
    std::size_t numberOfSimulations{100'000};
    std::size_t maxNationalQuotaUsesPerCountry{2};
    std::size_t nationalQuotaSizePerEvent{4};
    bool enableNationalQuota{true};
    bool verboseSingleSeason{false};
    unsigned int threadCount{0}; 
};

JumpResult simulateSingleJump(
    const Jumper& jumper,
    const Competition& competition,
    const double baseWindMetersPerSecond,
    std::mt19937& randomEngine);

std::vector<SeasonStatistics> runMonteCarloSimulations(
    const std::vector<Jumper>& worldCupJumpers,
    const std::vector<Jumper>& nationalQuotaJumpers,
    const std::vector<Competition>& calendar,
    const SimulationConfig& config);

}