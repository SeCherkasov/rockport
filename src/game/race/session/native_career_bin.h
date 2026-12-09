#pragma once
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace nfs::race::native {
// Called by the career RivalBio owner, at EEnterBin62C2D0's original point.
// activeSession preserves the original admission gate for baseline unlocks.
bool ApplyNativeEnterBin15(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,std::vector<std::uint8_t>& updated,
    std::string& error,bool activeSession=false);
// EEnterBin62C2D0 changes the rank and activates its authored objectives.
bool ApplyNativeEnterCareerBin(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,unsigned target,std::vector<std::uint8_t>& updated,
    std::string& error,bool activeSession=false);
// CompleteRankStep: only after the first rival movie has completed.
bool ApplyNativeFirstRivalIntroduced(std::span<const std::uint8_t> profile,
    std::vector<std::uint8_t>& updated,std::string& error);
// BeginSafehouseIncoming605560 publishes both gameplay placement selections.
bool ApplyNativeFirstSafehouseArrival(std::span<const std::uint8_t> profile,
    std::uint32_t respawnKey,std::vector<std::uint8_t>& updated,std::string& error);
// PerformZoneMenuAction612030 publishes selectedCollection and safehouseCollection.
bool ApplyNativeSafehouseArrival(std::span<const std::uint8_t> profile,
    std::uint32_t respawnKey,std::vector<std::uint8_t>& updated,std::string& error);
}
