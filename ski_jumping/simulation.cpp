#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <ranges>
#include <thread>
#include <unordered_map>

namespace ski_jumping
{

namespace
{

constexpr double roundToHalf(const double value)
{
    return std::round(value * 2.0) / 2.0;
}

double computeJudgeStylePoints(
    const Jumper& jumper,
    const double distanceRelativeToKPoint,
    std::array<double, 5>& judgeScores,
    std::mt19937& randomEngine)
{
    std::normal_distribution<double> judgeNoise{0.0, 0.45};
    const auto distanceBonus{std::clamp(distanceRelativeToKPoint * 0.025, -1.0, 0.7)};

    double minScore{20.0};
    double maxScore{0.0};
    double sumScores{0.0};

    for (auto& score : judgeScores)
    {
        const auto rawScore{jumper.styleSkill + distanceBonus + judgeNoise(randomEngine)};
        score = std::clamp(roundToHalf(rawScore), 10.0, 20.0);
        minScore = std::min(minScore, score);
        maxScore = std::max(maxScore, score);
        sumScores += score;
    }

    // odrzucenie najniższej i najwyższej noty
    return sumScores - minScore - maxScore;
}

// losowanie, w którym konkursie zostaną użyte kwoty krajowe
std::vector<bool> selectNationalQuotaEvents(
    const std::vector<Competition>& calendar,
    const std::unordered_map<std::string, std::vector<std::size_t>>& nationalPoolsByCountry,
    const std::size_t maxUsesPerCountry,
    std::mt19937& randomEngine)
{
    std::vector<bool> useNationalQuotaAtEvent(calendar.size(), false);
    std::unordered_map<std::string, std::vector<std::size_t>> eventsByCountry;

    for (std::size_t eventIndex{0}; eventIndex < calendar.size(); ++eventIndex)
    {
        const auto& country{calendar[eventIndex].country};
        if (nationalPoolsByCountry.contains(country))
        {
            eventsByCountry[country].push_back(eventIndex);
        }
    }

    for (auto& [country, eventIndices] : eventsByCountry)
    {
        std::ranges::shuffle(eventIndices, randomEngine);
        const auto usesCount{std::min(maxUsesPerCountry, eventIndices.size())};
        for (std::size_t i{0}; i < usesCount; ++i)
        {
            useNationalQuotaAtEvent[eventIndices[i]] = true;
        }
    }

    return useNationalQuotaAtEvent;
}

void simulateSingleSeason(
    const std::vector<Jumper>& allJumpersTemplate,
    const std::vector<std::size_t>& initialWorldCupSquadIds,
    const std::unordered_map<std::string, std::vector<std::size_t>>& initialNationalPools,
    const std::vector<Competition>& calendar,
    const SimulationConfig& config,
    std::vector<SeasonStatistics>& localStats,
    std::mt19937& randomEngine,
    const bool printVerbose)
{
    const auto totalJumpersCount{allJumpersTemplate.size()};
    std::vector<int> seasonPoints(totalJumpersCount, 0);

    // stawka PŚ i kwoty krajowe
    auto activeWorldCupSquad{initialWorldCupSquadIds};
    auto nationalPools{initialNationalPools};

    std::vector<bool> useNationalQuotaAtEvent(calendar.size(), false);
    if (config.enableNationalQuota)
    {
        useNationalQuotaAtEvent = selectNationalQuotaEvents(
            calendar, nationalPools, config.maxNationalQuotaUsesPerCountry, randomEngine);
    }

    std::vector<CompetitionEntry> entries;
    entries.reserve(activeWorldCupSquad.size() + config.nationalQuotaSizePerEvent);

    std::normal_distribution<double> eventWindDistribution{0.0, 0.85};

    for (std::size_t eventIdx{0}; eventIdx < calendar.size(); ++eventIdx)
    {
        const auto& competition{calendar[eventIdx]};
        entries.clear();

        // zawodnicy z aktualnej stawki PŚ
        for (const auto jumperId : activeWorldCupSquad)
        {
            entries.push_back(CompetitionEntry{jumperId, false, {}, {}, 0.0});
        }

        // ewentualna kwota krajowa
        const bool isNationalQuotaActive{useNationalQuotaAtEvent[eventIdx]};
        if (isNationalQuotaActive)
        {
            const auto poolIt{nationalPools.find(competition.country)};
            if (poolIt != nationalPools.end())
            {
                const auto& countryPool{poolIt->second};
                const auto quotaCount{std::min(config.nationalQuotaSizePerEvent, countryPool.size())};
                for (std::size_t q{0}; q < quotaCount; ++q)
                {
                    entries.push_back(CompetitionEntry{countryPool[q], true, {}, {}, 0.0});
                }
            }
        }

        // pierwsza seria
        const auto baseWindRound1{std::clamp(eventWindDistribution(randomEngine), -2.5, 2.5)};
        for (auto& entry : entries)
        {
            entry.firstRound = simulateSingleJump(
                allJumpersTemplate[entry.jumperId], competition, baseWindRound1, randomEngine);
            entry.totalCompetitionPoints = entry.firstRound.totalPoints;
        }

        // sortowanie
        std::ranges::sort(entries, [](const CompetitionEntry& lhs, const CompetitionEntry& rhs) {
            return lhs.firstRound.totalPoints > rhs.firstRound.totalPoints;
        });

        // druga seria
        const auto finalistsCount{std::min<std::size_t>(30, entries.size())};
        const auto baseWindRound2{std::clamp(eventWindDistribution(randomEngine), -2.5, 2.5)};
        for (std::size_t i{0}; i < finalistsCount; ++i)
        {
            entries[i].secondRound = simulateSingleJump(
                allJumpersTemplate[entries[i].jumperId], competition, baseWindRound2, randomEngine);
            entries[i].totalCompetitionPoints =
                entries[i].firstRound.totalPoints + entries[i].secondRound.totalPoints;
        }

        // sortowanie wyników końcowych
        std::sort(entries.begin(), entries.begin() + static_cast<std::ptrdiff_t>(finalistsCount),
            [](const CompetitionEntry& lhs, const CompetitionEntry& rhs) {
                return lhs.totalCompetitionPoints > rhs.totalCompetitionPoints;
            });

        // przyznanie punktów
        for (std::size_t place{0}; place < finalistsCount; ++place)
        {
            seasonPoints[entries[place].jumperId] += fisWorldCupPoints[place];
        }

        if (printVerbose)
        {
            const auto& winner{allJumpersTemplate[entries[0].jumperId]};
            std::cout << "Konkurs " << std::setw(2) << (eventIdx + 1) << " (" << competition.city
                      << ", K" << static_cast<int>(competition.kPoint)
                      << (isNationalQuotaActive ? ", +kwota krajowa" : "") << "): "
                      << winner.firstName << " " << winner.lastName << " (" << winner.country << ") - "
                      << std::fixed << std::setprecision(1) << entries[0].totalCompetitionPoints << " pkt\n";
        }

        // mechanizm wymiany skoczków (kwota krajowa <-> PŚ)
        if (isNationalQuotaActive)
        {
            const auto& hostCountry{competition.country};
            std::vector<std::pair<std::size_t, std::size_t>> hostRegularPlacements; // (miejsce, jumperId)
            std::vector<std::pair<std::size_t, std::size_t>> hostQuotaPlacements;   // (miejsce, jumperId)

            for (std::size_t rank{0}; rank < entries.size(); ++rank)
            {
                const auto id{entries[rank].jumperId};
                if (allJumpersTemplate[id].country == hostCountry)
                {
                    if (entries[rank].isNationalQuotaStart)
                    {
                        hostQuotaPlacements.emplace_back(rank, id);
                    }
                    else
                    {
                        hostRegularPlacements.emplace_back(rank, id);
                    }
                }
            }

            auto& countryPool{nationalPools[hostCountry]};
            std::size_t quotaIdx{0};
            std::size_t regularRevIdx{hostRegularPlacements.size()};

            while (quotaIdx < hostQuotaPlacements.size() && regularRevIdx > 0)
            {
                const auto [quotaRank, promotedId] = hostQuotaPlacements[quotaIdx];
                const auto [regularRank, demotedId] = hostRegularPlacements[regularRevIdx - 1];

                if (quotaRank < regularRank)
                {
                    auto wcIt{std::ranges::find(activeWorldCupSquad, demotedId)};
                    auto poolIt{std::ranges::find(countryPool, promotedId)};
                    if (wcIt != activeWorldCupSquad.end() && poolIt != countryPool.end())
                    {
                        *wcIt = promotedId;
                        *poolIt = demotedId;
                        localStats[promotedId].squadPromotions++;

                        if (printVerbose)
                        {
                            std::cout << "  [WYMIANA " << hostCountry << " w " << competition.city << "] "
                                      << allJumpersTemplate[promotedId].firstName << " "
                                      << allJumpersTemplate[promotedId].lastName << " (m. " << (quotaRank + 1)
                                      << ") zastepuje " << allJumpersTemplate[demotedId].firstName << " "
                                      << allJumpersTemplate[demotedId].lastName << " (m. " << (regularRank + 1)
                                      << ")\n";
                        }
                    }
                    ++quotaIdx;
                    --regularRevIdx;
                }
                else
                {
                    break;
                }
            }
        }
    }

    // klasyfikacja generalna
    std::vector<std::size_t> finalOrder(totalJumpersCount);
    for (std::size_t i{0}; i < totalJumpersCount; ++i)
    {
        finalOrder[i] = i;
        localStats[i].totalPointsAccumulated += static_cast<double>(seasonPoints[i]);
    }

    std::ranges::sort(finalOrder, [&seasonPoints](const std::size_t a, const std::size_t b) {
        return seasonPoints[a] > seasonPoints[b];
    });

    if (!finalOrder.empty())
    {
        localStats[finalOrder[0]].crystalGlobeWins++;
    }
    const auto podiumLimit{std::min<std::size_t>(3, finalOrder.size())};
    for (std::size_t i{0}; i < podiumLimit; ++i)
    {
        localStats[finalOrder[i]].podiumFinishes++;
    }
    const auto topTenLimit{std::min<std::size_t>(10, finalOrder.size())};
    for (std::size_t i{0}; i < topTenLimit; ++i)
    {
        localStats[finalOrder[i]].topTenFinishes++;
    }
}

} 

JumpResult simulateSingleJump(
    const Jumper& jumper,
    const Competition& competition,
    const double baseWindMetersPerSecond,
    std::mt19937& randomEngine)
{
    JumpResult result{};

    // wiatr dla konkretnego skoku = wiatr bazowy serii + lokalny podmuch
    std::normal_distribution<double> gustDistribution{0.0, 0.35};
    const auto windSpeed{std::clamp(baseWindMetersPerSecond + gustDistribution(randomEngine), -3.0, 3.0)};

    // przeliczniki FIS (zależne od typu skoczni)
    double pointsPerMeter{1.8};
    double baseKPointScore{60.0};
    double windFactorPointsPerMs{10.8};
    double baseWindMetersPerMs{5.8};

    switch (competition.hillType)
    {
        case HillType::Normal:
            pointsPerMeter = 2.0;
            baseKPointScore = 60.0;
            windFactorPointsPerMs = 8.0;
            baseWindMetersPerMs = 4.2;
            break;
        case HillType::Large:
            pointsPerMeter = 1.8;
            baseKPointScore = 60.0;
            windFactorPointsPerMs = 10.8;
            baseWindMetersPerMs = 5.8;
            break;
        case HillType::Flying:
            pointsPerMeter = 1.2;
            baseKPointScore = 120.0;
            windFactorPointsPerMs = 14.4;
            baseWindMetersPerMs = 11.0;
            break;
    }

    // rekompensata za wiatr
    const auto windCompensation{-windSpeed * windFactorPointsPerMs};
    result.wind = WindConditions{windSpeed, windCompensation};

    // wpływ wiatru i lotności obiektu
    const auto effectiveWindSkill{(windSpeed >= 0.0) ? jumper.windSkill : (2.0 - jumper.windSkill)};
    const auto windDistanceEffectMeters{windSpeed * baseWindMetersPerMs * effectiveWindSkill};
    const auto flightProfileBonusMeters{(jumper.windSkill - 1.05) * competition.flightProfile * 18.0};

    // odległość względem punktu K: strength * K + losowe zaburzenie + wpływ wiatru + profil skoczni
    std::normal_distribution<double> jumpRandomness{0.0, jumper.consistency * competition.kPoint};
    const auto rawDistance{
        jumper.strength * competition.kPoint
        + jumpRandomness(randomEngine)
        + windDistanceEffectMeters
        + flightProfileBonusMeters
    };

    result.distanceMeters = std::max(0.5 * competition.kPoint, roundToHalf(rawDistance));
    result.distanceRelativeToKPoint = result.distanceMeters - competition.kPoint;

    const auto distancePoints{baseKPointScore + result.distanceRelativeToKPoint * pointsPerMeter};
    result.stylePoints = computeJudgeStylePoints(
        jumper, result.distanceRelativeToKPoint, result.judgeScores, randomEngine);

    result.totalPoints = std::max(0.0, distancePoints + result.stylePoints + result.wind.compensationPoints);
    return result;
}

std::vector<SeasonStatistics> runMonteCarloSimulations(
    const std::vector<Jumper>& worldCupJumpers,
    const std::vector<Jumper>& nationalQuotaJumpers,
    const std::vector<Competition>& calendar,
    const SimulationConfig& config)
{
    std::vector<Jumper> allJumpers;
    allJumpers.reserve(worldCupJumpers.size() + nationalQuotaJumpers.size());
    allJumpers.insert(allJumpers.end(), worldCupJumpers.begin(), worldCupJumpers.end());
    allJumpers.insert(allJumpers.end(), nationalQuotaJumpers.begin(), nationalQuotaJumpers.end());

    std::vector<std::size_t> initialWorldCupIds;
    initialWorldCupIds.reserve(worldCupJumpers.size());
    for (const auto& jumper : worldCupJumpers)
    {
        initialWorldCupIds.push_back(jumper.id);
    }

    std::unordered_map<std::string, std::vector<std::size_t>> initialNationalPools;
    for (const auto& jumper : nationalQuotaJumpers)
    {
        initialNationalPools[jumper.country].push_back(jumper.id);
    }

    const auto detectedThreads{std::max(1u, std::thread::hardware_concurrency())};
    const auto numThreads{
        config.verboseSingleSeason
            ? 1u
            : (config.threadCount > 0 ? config.threadCount : detectedThreads)};

    std::vector<std::vector<SeasonStatistics>> threadStatistics(
        numThreads, std::vector<SeasonStatistics>(allJumpers.size()));
    for (auto& statsVec : threadStatistics)
    {
        for (std::size_t i{0}; i < allJumpers.size(); ++i)
        {
            statsVec[i].jumperId = i;
        }
    }

    const auto simulationsPerThread{config.numberOfSimulations / numThreads};
    const auto remainderSimulations{config.numberOfSimulations % numThreads};

    std::random_device randomDevice;
    std::vector<std::uint32_t> seeds(numThreads);
    for (auto& seed : seeds)
    {
        seed = randomDevice();
    }

    std::vector<std::thread> workers;
    workers.reserve(numThreads);

    for (unsigned int t{0}; t < numThreads; ++t)
    {
        const auto countForThisThread{simulationsPerThread + (t < remainderSimulations ? 1 : 0)};
        workers.emplace_back([&, t, countForThisThread]() {
            std::mt19937 engine{seeds[t]};
            for (std::size_t sim{0}; sim < countForThisThread; ++sim)
            {
                const bool shouldPrint{config.verboseSingleSeason && t == 0 && sim == 0};
                simulateSingleSeason(
                    allJumpers,
                    initialWorldCupIds,
                    initialNationalPools,
                    calendar,
                    config,
                    threadStatistics[t],
                    engine,
                    shouldPrint);
            }
        });
    }

    for (auto& worker : workers)
    {
        worker.join();
    }

    // agregacja wyników
    std::vector<SeasonStatistics> mergedStats(allJumpers.size());
    for (std::size_t i{0}; i < allJumpers.size(); ++i)
    {
        mergedStats[i].jumperId = i;
        for (unsigned int t{0}; t < numThreads; ++t)
        {
            mergedStats[i].crystalGlobeWins += threadStatistics[t][i].crystalGlobeWins;
            mergedStats[i].podiumFinishes += threadStatistics[t][i].podiumFinishes;
            mergedStats[i].topTenFinishes += threadStatistics[t][i].topTenFinishes;
            mergedStats[i].squadPromotions += threadStatistics[t][i].squadPromotions;
            mergedStats[i].totalPointsAccumulated += threadStatistics[t][i].totalPointsAccumulated;
        }
    }

    std::ranges::sort(mergedStats, [](const SeasonStatistics& lhs, const SeasonStatistics& rhs) {
        if (lhs.crystalGlobeWins != rhs.crystalGlobeWins)
        {
            return lhs.crystalGlobeWins > rhs.crystalGlobeWins;
        }
        return lhs.totalPointsAccumulated > rhs.totalPointsAccumulated;
    });

    return mergedStats;
}

}