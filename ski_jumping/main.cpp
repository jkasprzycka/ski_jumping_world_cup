#include "data_loader.hpp"
#include "models.hpp"
#include "simulation.hpp"

#include <chrono>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace
{

void printUsage(const char* programName)
{
    std::cout << "Uzycie: " << programName
              << " [liczba_symulacji] [katalog_danych] [opcje]\n"
              << "  liczba_symulacji : domyslnie 100000 (np. 1000000)\n"
              << "  katalog_danych   : domyslnie ../data\n"
              << "Opcje:\n"
              << "  --verbose        : wypisuje przebieg 1 przykladowego sezonu\n"
              << "  --no-quota       : wylacza kwote krajowa i wymiany zawodnikow\n"
              << "  --help           : wyswietla te pomoc\n";
}

} // namespace

int main(int argc, char* argv[])
{
    ski_jumping::SimulationConfig config{};
    std::filesystem::path dataDirectory{"../data"};

    try
    {
        std::vector<std::string> positionalArguments;
        for (int i{1}; i < argc; ++i)
        {
            const std::string arg{argv[i]};
            if (arg == "--help" || arg == "-h")
            {
                printUsage(argv[0]);
                return EXIT_SUCCESS;
            }
            else if (arg == "--verbose")
            {
                config.verboseSingleSeason = true;
            }
            else if (arg == "--no-quota")
            {
                config.enableNationalQuota = false;
            }
            else
            {
                positionalArguments.push_back(arg);
            }
        }

        if (!positionalArguments.empty())
        {
            config.numberOfSimulations = std::stoull(positionalArguments[0]);
        }
        if (positionalArguments.size() >= 2)
        {
            dataDirectory = positionalArguments[1];
        }

        const auto calendarPath{dataDirectory / "calendar_26_27.csv"};
        const auto wcJumpersPath{dataDirectory / "world_cup_jumpers.csv"};
        const auto nqJumpersPath{dataDirectory / "national_quota_jumpers.csv"};

        const auto calendar{ski_jumping::loadCalendarFromCsv(calendarPath)};
        const auto worldCupJumpers{ski_jumping::loadJumpersFromCsv(wcJumpersPath, false, 0)};
        const auto nationalQuotaJumpers{
            ski_jumping::loadJumpersFromCsv(nqJumpersPath, true, worldCupJumpers.size())};

        std::vector<ski_jumping::Jumper> allJumpers;
        allJumpers.reserve(worldCupJumpers.size() + nationalQuotaJumpers.size());
        allJumpers.insert(allJumpers.end(), worldCupJumpers.begin(), worldCupJumpers.end());
        allJumpers.insert(allJumpers.end(), nationalQuotaJumpers.begin(), nationalQuotaJumpers.end());

        std::cout << "----- Symulacja Pucharu Swiata w Skokach Narciarskich 2026/2027 -----\n";
        std::cout << "Liczba konkursow w sezonie : " << calendar.size() << "\n";
        std::cout << "Zawodnicy PS : " << worldCupJumpers.size() << "\n";
        std::cout << "Rezerwa krajowa  : " << nationalQuotaJumpers.size() << "\n";
        std::cout << "Kwota krajowa (max 2x)     : " << (config.enableNationalQuota ? "WLACZONA" : "WYLACZONA") << "\n";
        std::cout << "Liczba symulacji sezonow   : " << config.numberOfSimulations << "\n\n";

        const auto startTime{std::chrono::high_resolution_clock::now()};
        const auto statistics{ski_jumping::runMonteCarloSimulations(
            worldCupJumpers, nationalQuotaJumpers, calendar, config)};
        const auto endTime{std::chrono::high_resolution_clock::now()};
        const auto elapsedMs{
            std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count()};

        std::cout << "\nCzas obliczen: " << elapsedMs << " ms\n\n";
        std::cout << std::left << std::setw(4) << "#"
                  << std::setw(28) << "Zawodnik"
                  << std::setw(6) << "Kraj"
                  << std::setw(9) << "Pula"
                  << std::right << std::setw(22) << "Krysztalowa Kula [%]"
                  << std::setw(12) << "Podium [%]"
                  << std::setw(12) << "Top 10 [%]"
                  << std::setw(11) << "Sr. pkt"
                  << std::setw(11) << "Awanse/sez"
                  << "\n";
        std::cout << std::string(115, '-') << "\n";

        const auto totalSims{static_cast<double>(config.numberOfSimulations)};
        const auto rowsToPrint{std::min<std::size_t>(25, statistics.size())};
        std::cout << std::fixed << std::setprecision(2);

        for (std::size_t i{0}; i < rowsToPrint; ++i)
        {
            const auto& stat{statistics[i]};
            const auto& jumper{allJumpers[stat.jumperId]};
            const auto fullName{jumper.firstName + " " + jumper.lastName};

            std::cout << std::left << std::setw(4) << (i + 1)
                      << std::setw(28) << fullName
                      << std::setw(6) << jumper.country
                      << std::setw(9) << (jumper.isNationalQuotaPool ? "COC/FIS" : "PS")
                      << std::right << std::setw(22) << (100.0 * static_cast<double>(stat.crystalGlobeWins) / totalSims)
                      << std::setw(12) << (100.0 * static_cast<double>(stat.podiumFinishes) / totalSims)
                      << std::setw(12) << (100.0 * static_cast<double>(stat.topTenFinishes) / totalSims)
                      << std::setw(11) << (stat.totalPointsAccumulated / totalSims)
                      << std::setw(11) << (static_cast<double>(stat.squadPromotions) / totalSims)
                      << "\n";
        }

        const std::filesystem::path outputCsv{"results_summary.csv"};
        ski_jumping::saveResultsToCsv(outputCsv, allJumpers, statistics, config.numberOfSimulations);
        std::cout << "\nPelna tabela dla wszystkich " << allJumpers.size()
                  << " zawodnikow zapisana do pliku: " << outputCsv.string() << "\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "Blad programu: " << e.what() << "\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}