#pragma once

#include "models.hpp"

#include <filesystem>
#include <vector>

namespace ski_jumping
{

std::vector<Competition> loadCalendarFromCsv(const std::filesystem::path& filePath);
std::vector<Jumper> loadJumpersFromCsv(
    const std::filesystem::path& filePath,
    const bool isNationalQuotaPool,
    const std::size_t startingId = 0);

void saveResultsToCsv(
    const std::filesystem::path& outputPath,
    const std::vector<Jumper>& allJumpers,
    const std::vector<SeasonStatistics>& statistics,
    const std::size_t numberOfSimulations);

}