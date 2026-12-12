#pragma once

#include <array>
#include <cstddef>
#include <string>

namespace ski_jumping
{

// punktacja PŚ
inline constexpr std::array<int, 30> fisWorldCupPoints{
    100, 80, 60, 50, 45, 40, 36, 32, 29, 26,
     24, 22, 20, 18, 16, 15, 14, 13, 12, 11,
     10,  9,  8,  7,  6,  5,  4,  3,  2,  1
};

enum class HillType
{
    Normal, // NH (skocznia normalna: 2.0 pkt/m, baza 60 pkt)
    Large,  // LH (skocznia duża: 1.8 pkt/m, baza 60 pkt)
    Flying  // FH (skocznia mamucia: 1.2 pkt/m, baza 120 pkt)
};

struct Competition
{
    std::string city{};
    std::string country{};
    std::string hillName{};
    double kPoint{120.0};
    double hillSize{134.0};
    HillType hillType{HillType::Large};
    double flightProfile{0.5}; // jak bardzo skocznia premiuje lotników (0.2 = siłowa, 0.85+ = lotna LH, 1.5 = mamucia)
};

struct WindConditions
{
    double windSpeedMetersPerSecond{0.0}; // > 0 wiatr pod narty, < 0 wiatr w plecy
    double compensationPoints{0.0};       // ujemne za wiatr pod narty, dodatnie za wiatr w plecy
};

struct JumpResult
{
    double distanceMeters{0.0};
    double distanceRelativeToKPoint{0.0};
    std::array<double, 5> judgeScores{};
    double stylePoints{0.0};
    WindConditions wind{};
    double totalPoints{0.0};
};

struct Jumper
{
    std::size_t id{0};
    std::string firstName{};
    std::string lastName{};
    std::string country{};
    double strength{1.0};        // bazowy mnożnik odległości względem punktu K
    double consistency{0.04};    // odchylenie standardowe losowości skoku
    double styleSkill{17.5};     // typowa ocena jednego sędziego
    double windSkill{1.0};       // umiejętność wykorzystania wiatru pod narty i lotności skoczni
    int currentSeasonPoints{0};  // aktualna liczba punktów na danym etapie sezonu
    bool isNationalQuotaPool{false};
};

struct CompetitionEntry
{
    std::size_t jumperId{0};
    bool isNationalQuotaStart{false};
    JumpResult firstRound{};
    JumpResult secondRound{};
    double totalCompetitionPoints{0.0};
};

struct SeasonStatistics
{
    std::size_t jumperId{0};
    std::size_t crystalGlobeWins{0};
    std::size_t podiumFinishes{0};
    std::size_t topTenFinishes{0};
    std::size_t squadPromotions{0}; // ile razy skoczek z kwoty krajowej awansował do głównej kadry
    double totalPointsAccumulated{0.0};
};

}