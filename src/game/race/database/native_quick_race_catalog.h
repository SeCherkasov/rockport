#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace nfs::race::native {
struct NativeRaceScore {
    std::uint32_t eventHash=0,flags=0;
    float value=0;
    std::uint16_t packedTopSpeed=0,packedAverageSpeed=0;
};
const NativeRaceScore* FindNativeRaceScore(std::span<const NativeRaceScore> scores,unsigned eventHash);
struct NativeQuickRaceEvent {
    std::uint32_t collectionKey=0,eventHash=0,nameHash=0;
    std::string eventId, vault, binVault;
    int type=-1, region=-1, group=0;
    unsigned laps=0;
    float lengthMeters=0;
    float scoreValue=0;
    std::uint32_t baselineScoreFlags=0;
    std::uint32_t catalogFlags=0; // Original filtering predicates, retained across selection.
    bool careerEvent=false; // The bin's ordinary EventHash_601060 list.
    bool locked=true;
    bool awardsChallengeParts=false;
};
struct NativeQuickRaceFilter {
    int type=1; // RaceType: p2p0, circuit1, drag2, knockout3, tollbooth4, speedtrap5.
    int region=3; // Three is the original all-regions selector.
    unsigned unlockMask=1; // TrackMode/Any_576790: bit0 career, bit1 completed, bit2 LAN.
    bool unlockAll=false, collectorsEdition=false;
    bool burgerKingUnlocked=false, burgerKingDisabled=false;
    bool useProfileScores=false; // Also distinguishes a loaded empty score block from ResetScores.
};
// UIQRTrackSelect's actual bin lists and availability checks. A loaded
// profile supplies its saved race score flags; without useProfileScores an
// empty span uses the database's normal ResetScores baseline.
class NativeQuickRaceCatalog {
public:
    bool Load(const std::filesystem::path& resourceRoot,std::string& error);
    std::vector<NativeQuickRaceEvent> Select(const NativeQuickRaceFilter&,
                                            std::span<const NativeRaceScore> scores={}) const;
    std::vector<NativeQuickRaceEvent> SelectCareer(unsigned tier,
        std::span<const NativeRaceScore> scores={}) const;
    std::span<const NativeQuickRaceEvent> Events() const { return events_; }
    unsigned BurgerKingEventHash() const { return burgerKing_; }
    static bool ReadProfileScores(std::span<const std::uint8_t> profile,
                                  std::vector<NativeRaceScore>&,std::string& error);
private:
    std::vector<NativeQuickRaceEvent> events_;
    std::vector<std::uint32_t> excluded_,collectors_;
    std::uint32_t burgerKing_=0;
};
}
