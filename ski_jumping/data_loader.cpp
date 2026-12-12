#include "data_loader.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace ski_jumping
{

namespace
{

std::vector<std::string> splitCsvLine(const std::string& line)
{
    std::vector<std::string> columns;
    std::istringstream lineStream{line};
    for (std::string entry; std::getline(lineStream, entry, ',');)
    {
        if (!entry.empty() && entry.back() == '\r')
        {
            entry.pop_back();
        }
        columns.push_back(entry);
    }
    return columns;
}

HillType parseHillType(const std::string& token)
{
    if (token == "NH")
    {
        return HillType::Normal;
    }
    if (token == "LH")
    {
        return HillType::Large;
    }
    if (token == "FH")
    {
        return HillType::Flying;
    }
    throw std::runtime_error("Nieznany typ skoczni " + token);
}

}

std::vector<Competition> loadCalendarFromCsv(const std::filesystem::path& filePath)
{
    if (!std::filesystem::exists(filePath))
    {
        throw std::invalid_argument("Plik kalendarza nie istnieje: " + filePath.string());
    }

    auto file{std::ifstream{filePath}};
    std::string header{};
    std::getline(file, header);

    std::vector<Competition> calendar;
    calendar.reserve(32);

    for (std::string line; std::getline(file, line);)
    {
        if (line.empty())
        {
            continue;
        }
        const auto columns{splitCsvLine(line)};
        if (columns.size() != 7)
        {
            throw std::runtime_error("Niepoprawny format wiersza w pliku kalendarza: " + line);
        }

        calendar.push_back(Competition{
            columns[0],
            columns[1],
            columns[2],
            std::stod(columns[3]),
            std::stod(columns[4]),
            parseHillType(columns[5]),
            std::stod(columns[6])
        });
    }

    calendar.shrink_to_fit();
    return calendar;
}

std::vector<Jumper> loadJumpersFromCsv(
    const std::filesystem::path& filePath,
    const bool isNationalQuotaPool,
    const std::size_t startingId)
{
    if (!std::filesystem::exists(filePath))
    {
        throw std::invalid_argument("Plik zawodnikow nie istnieje: " + filePath.string());
    }

    auto file{std::ifstream{filePath}};
    std::string header{};
    std::getline(file, header);

    std::vector<Jumper> jumpers;
    jumpers.reserve(64);
    auto nextId{startingId};

    for (std::string line; std::getline(file, line);)
    {
        if (line.empty())
        {
            continue;
        }
        const auto columns{splitCsvLine(line)};
        if (columns.size() != 7)
        {
            throw std::runtime_error("Niepoprawny format wiersza w pliku zawodnikow: " + line);
        }

        jumpers.push_back(Jumper{
            nextId++,
            columns[0],
            columns[1],
            columns[2],
            std::stod(columns[3]),
            std::stod(columns[4]),
            std::stod(columns[5]),
            std::stod(columns[6]),
            0,
            isNationalQuotaPool
        });
    }

    jumpers.shrink_to_fit();
    return jumpers;
}

void saveResultsToCsv(
    const std::filesystem::path& outputPath,
    const std::vector<Jumper>& allJumpers,
    const std::vector<SeasonStatistics>& statistics,
    const std::size_t numberOfSimulations)
{
    auto file{std::ofstream{outputPath}};
    if (!file.is_open())
    {
        throw std::runtime_error("Nie mozna otworzyc pliku wynikowego do zapisu: " + outputPath.string());
    }

    file << "rank,first_name,last_name,country,starting_pool,crystal_globe_prob_pct,podium_prob_pct,top10_prob_pct,avg_points,avg_promotions_per_season\n";
    file << std::fixed << std::setprecision(4);

    const auto totalSims{static_cast<double>(numberOfSimulations)};
    for (std::size_t rank{0}; rank < statistics.size(); ++rank)
    {
        const auto& stat{statistics[rank]};
        const auto& jumper{allJumpers[stat.jumperId]};
        const auto globeProb{100.0 * static_cast<double>(stat.crystalGlobeWins) / totalSims};
        const auto podiumProb{100.0 * static_cast<double>(stat.podiumFinishes) / totalSims};
        const auto topTenProb{100.0 * static_cast<double>(stat.topTenFinishes) / totalSims};
        const auto avgPoints{stat.totalPointsAccumulated / totalSims};
        const auto avgPromotions{static_cast<double>(stat.squadPromotions) / totalSims};

        file << (rank + 1) << ","
             << jumper.firstName << ","
             << jumper.lastName << ","
             << jumper.country << ","
             << (jumper.isNationalQuotaPool ? "COC/FIS" : "WC") << ","
             << globeProb << ","
             << podiumProb << ","
             << topTenProb << ","
             << avgPoints << ","
             << avgPromotions << "\n";
    }
}

}