#pragma once

#include "game/race/session/native_race_launch.h"
#include "game/math/calculation.h"
#include "game/race/racers/racer_info.h"
#include "game/ai/pursuit/native_pursuit_policy.h"
#include <optional>
#include <array>

namespace nfs::ai {struct NativePursuitSnapshot;}

namespace nfs::race::native {
struct NativeRaceFinisher {
    unsigned position=0;
    float progress=0;
    bool player=false,finished=false,eliminated=false;
    float speedtrapScore=0;
};
// Recorded at the actual player finish, before the result screen takes input.
// Physical distance is integrated from velocity by UpdateRacerProgress; route
// progress is a separate measurement and never supplies average speed.
struct NativeRaceCompletion {
    NativeDriveMode mode=NativeDriveMode::QuickRace;
    NativeQuickRaceEvent event;
    unsigned position=0;
    bool timeExpired=false;
    bool vehicleFailed=false;
    bool epicEndingComplete=false;
    std::optional<ai::NativePursuitSnapshot> challengePursuit;
    float speedtrapScore=0;
    float elapsedSeconds=0,bestLapSeconds=0,topSpeed=0;
    int trafficCollisions=0;
    math::Calculation averageSpeed=0;
    float distanceTravelled=0,routeLength=0,initialRating=0;
    std::vector<float> lapSeconds;
    std::vector<NativeRaceFinisher> racers;
};
class NativeRaceMeasurements {
public:
    void Observe(std::span<const float,3> velocity,float seconds,float elapsed);
    void CompleteLap(float elapsed);
    void Publish(NativeRaceCompletion&) const;
    // RacerInfo owners consumed by PostRace 5970E0/5974B0, independent of HUD.
    void ObserveProgress(unsigned position,float fraction,unsigned lap,bool finished,bool retired,unsigned failure=0);
    void PerfectShift();
    void TrafficClaim();
    void Finalize(unsigned raceType,unsigned laps,unsigned failure=0);
    RacerInfo& Record() {return racer_;}
    const RacerInfo& Record() const {return racer_;}
    std::span<const float> Laps() const {return laps_;}
private:
    RacerInfo racer_{};
    float lapStart_=0;
    std::vector<float> laps_;
};
struct NativeCareerBinProgress {unsigned milestones=0,wins=0;bool present=false;};
bool ReadNativeCareerBinProgress(std::span<const std::uint8_t> profile,
                                 std::array<NativeCareerBinProgress,16>& bins,std::string& error);
float DecodeNativeCareerRating(unsigned short fraction);
bool PublishNativeOpponentFinishRating(std::vector<std::uint8_t>& profile,
    const NativeRaceCompletion& finish,float& rating,std::string& error);
// Transactional: failure leaves output untouched. Unsupported script/event
// effects are refused before publishing a partially updated profile.
bool ApplyNativeCareerResult(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const NativeRaceCompletion&,
    std::vector<std::uint8_t>& output,std::string& error);
bool ApplyNativeChallengePartsAward(std::span<const std::uint8_t> profile,
    std::vector<std::uint8_t>& output,std::string& error);
bool ApplyNativeChallengeResult(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const NativeRaceCompletion&,
    std::vector<std::uint8_t>& output,std::string& error);
// Applies one terminal pursuit to its actual FEPlayerCarDB record and the
// serialized pursuit history. The caller consumes the outcome exactly once.
bool ApplyNativeCustomCar(std::span<const std::uint8_t>,const frontend::native::NativePlayerCar&,
        unsigned& created,std::vector<std::uint8_t>&,std::string&);
bool DeleteNativeCustomCar(std::span<const std::uint8_t>,unsigned,std::vector<std::uint8_t>&,std::string&);
bool ApplyNativeCustomPaint(std::span<const std::uint8_t>,unsigned recordKey,std::int16_t part,
                           std::vector<std::uint8_t>&,std::string&);
bool ApplyNativeCustomParts(const std::filesystem::path&,std::span<const std::uint8_t>,unsigned recordKey,
                           std::span<const std::int16_t> parts,std::vector<std::uint8_t>&,std::string&);
bool ApplyNativeCustomPerformance(const std::filesystem::path&,std::span<const std::uint8_t>,unsigned recordKey,
                                 std::span<const unsigned> levels,std::vector<std::uint8_t>&,std::string&);
bool SellNativeCareerCar(std::vector<std::uint8_t>& profile,const frontend::native::NativePlayerCar& car,
                         std::string& error);
bool ApplyNativeFirstCarPurchase(std::span<const std::uint8_t> profile,
    const frontend::native::NativePlayerCar& car,std::vector<std::uint8_t>& output,std::string& error);
bool ApplyNativePursuitResult(std::span<const std::uint8_t> profile,unsigned recordKey,
    const ai::NativePursuitSnapshot&,std::vector<std::uint8_t>& output,std::string& error);
// Writes a new MC02 copy only; an existing destination is never replaced.
bool WriteNativeCareerResultCopy(const std::filesystem::path& source,
    const std::filesystem::path& destination,std::span<const std::uint8_t> profile,
    std::string& error);
// The loaded container is the optimistic concurrency witness. Edited in-memory
// options are intentionally independent of this unchanged disk snapshot.
bool CommitNativeCareerResult(const std::filesystem::path& source,
    std::span<const std::uint8_t> expectedContainer,std::span<const std::uint8_t> profile,
    std::vector<std::uint8_t>& publishedContainer,std::string& error);
}
