#pragma once

#include "game/car/parts/native_car_part_resolver.h"
#include <array>
#include <unordered_map>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace nfs::frontend::native {
bool ReadNativeCareerBounty(std::span<const std::uint8_t> profile,
                            std::uint32_t& bounty, std::string& error);
std::string FormatNativeCareerAmount(std::uint32_t amount);

struct NativePlayerCarRide {
    std::uint32_t recordKey = 0, frontendKey = 0, physicsKey = 0;
    std::string modelName;
    std::array<std::int16_t,139> parts{};
    std::array<unsigned,8> upgrades{};
    bool hasUpgradePackage = false;
    float heat = 0;
    bool hasCareerHeat = false;
};
struct NativePlayerCar : NativePlayerCarRide {
    std::uint32_t flags = 0, nameHash = 0, makerLogo = 0, secondaryLogo = 0;
    // The FEng HUD reads the customization row itself, including absent parts.
    std::array<std::int16_t,4> hudParts{-1,-1,-1,-1};
    unsigned price = 0;
    unsigned bounty = 0, fines = 0, impoundState = 0;
    unsigned char strikeBoxes = 0;
    std::int8_t strikes = -1;
    unsigned modelIndex = 0xffffffffu;
    int tier = 15;
    bool locked = true;
    bool careerAvailable = false;
    std::array<float,3> performance{}; // Top speed, handling, acceleration.
    bool performanceValid = false;
    unsigned ImpoundReleaseCost() const { return price >> 2; } // ScaledAttribute_581760.
    unsigned ImpoundReleaseQuote() const { return unsigned(float(ImpoundReleaseCost())); }
};
// Updates a copy only; disk persistence remains with the session's save owner.
bool ReleaseNativeImpoundedCar(std::span<const std::uint8_t>,const NativePlayerCar&,bool marker,
                              std::vector<std::uint8_t>&,std::string& error);
// Profile images retain the original 200-record table and 75 customization
// rows. An empty profile uses FEPlayerCarDB::Reset's actual resource image.
class NativePlayerCarCatalog {
public:
    bool Load(const std::filesystem::path& root, std::span<const std::uint8_t> profile,
              std::string& error, bool collectorsEdition = false, bool unlockAll = false);
    std::span<const NativePlayerCar> Cars() const { return cars_; }
    const NativePlayerCar* FindRecord(std::uint32_t key) const;
    std::vector<NativePlayerCar> Rivals(int tier) const;
    // RaceVehicleCandidates61D8E0 selects up to three fallback vehicle keys.
    std::vector<unsigned> RaceVehicles(const std::array<float,3>& player,float minimum) const;
    bool RandomRaceRide(unsigned physicsKey,NativePlayerCarRide& ride,std::string& error) const;
    bool HasFreeCustomCarSlot() const { return freeCustomSlot_; }
    unsigned Cash() const { return cash_; }
    unsigned ReleaseMarkers() const { return releaseMarkers_; }
    unsigned ExtraStrikeMarkers() const { return extraStrikeMarkers_; }
    int CareerTier() const { return careerTier_; }
    bool CollectorsEdition() const { return collectorsEdition_; }
    std::uint32_t DefaultRecordKey() const { return defaultRecordKey_; }
private:
    struct RaceVehicleSpan {
        unsigned key;
        std::array<float,3> low,high;
    };
    std::vector<RaceVehicleSpan> raceSpans_;
    std::unordered_map<unsigned,std::string> raceModels_;
    NativeCarPartResolver raceParts_;
    std::vector<NativePlayerCar> cars_;
    unsigned cash_=0;
    unsigned releaseMarkers_=0,extraStrikeMarkers_=0;
    int careerTier_ = 15;
    bool freeCustomSlot_ = false;
    bool collectorsEdition_ = false;
    std::uint32_t defaultRecordKey_ = 0xffffffffu;
};
}
