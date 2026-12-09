#pragma once

#include "game/attrib/images/native_attribute_image.h"
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace nfs::frontend::native {class NativeCarPartResolver;}

namespace nfs::audio {

struct NativePursuitSoundTuning {
    float initialSpeechMinimum=0, lostNear=0, lostFar=0, lowSpeedMph=0, speechDeadline=0;
    static bool Read(const attrib::NativeAttributeImage&,NativePursuitSoundTuning&,std::string& error);
};
struct NativePursuitSoundParticipant {
    // Persistent IPursuit identity, never an individual cop or roster length.
    std::uintptr_t identity=0;
    bool playerPursuit=false; // IPursuit+8c
    bool ending=false;       // IPursuit+34
    bool inSight=false;      // IPursuit+28 (433910)
    int state=0;             // IPursuit+114
    float level=0;           // IPursuit+20
};
struct NativePursuitSoundVehicle {
    std::uintptr_t identity=0;
    float distance=65535;
    bool active=false,ground=true,pursuing=false,hasPursuitAI=true;
    float sightAge=99;
    bool roadblockMember=false,heardBySpeech=false;

};
struct NativePursuitSoundInput {
    std::span<const NativePursuitSoundParticipant> participants;
    std::span<const NativePursuitSoundVehicle> vehicles;
    bool speechEnabled=true, speechSuppressed=false;
    // Preserve the actual predicates; an absent speech manager supplies
    // copChannelFree=false and speechQuiet=true (7040C0 / completion719..).
    bool copChannelFree=false,speechQuiet=true,spottingHeld=false;
    bool helicopterVisible=false;
    float playerSpeedMph=0;
    // Least715B90: minimum voice+1dc over rows with voice+1d0>0, else65535.
    float nearestPursuerEventAge=65535;
    bool retirementHeard=false,selectedVoicePresent=false;
};

// Finite SoundAI startup/primary participant/phase/loss prefix. StepTask is
// admitted by the owner's 0.1s task (Construct7200C0), after pursuit sighting
// updates and before per-cop416B90. All timestamps use world ticks at4000Hz.
class NativePursuitSoundState final {
public:
    enum class InitialFlow : int { NoStep=-1,Ready=0,Selection=1,Spotting=2,Retirement=7,ModeTwoExit=8,Completion=999 };
    explicit NativePursuitSoundState(NativePursuitSoundTuning tuning);
    // Register only ground police admitted by NativePolicePopulation. The
    // existing CarTypeInfo resolver checks the actual ride.modelName. RoleC
    // comes from the original shuffled3..9 pool, never from a name heuristic.
    int RegisterGroundVoice(std::uintptr_t identity,std::string_view modelName,
        const frontend::native::NativeCarPartResolver&,bool atRoadblock=false);
    void RemoveGroundVoice(std::uintptr_t identity);
    int GroundVoiceRole(std::uintptr_t identity) const;
    bool IsSpottingCandidate(std::uintptr_t identity) const;
    void ResetPursuit(std::uint32_t worldTicks);
    void StepTask(std::uint32_t worldTicks,const NativePursuitSoundInput&);
    int Mode() const {return mode_;}                         // SoundAI+138
    unsigned ParticipantChanges() const {return changes_;}  // SoundAI+158
    float Elapsed() const {return elapsed_;}                // SoundAI+140
    int Phase() const {return phase_;}                      // SoundAI+1d4
    std::uintptr_t PlayerPursuit() const {return primary_;}  // SoundAI+130
    unsigned NearbyPursuers() const {return nearby_;}       // SoundAI+148
    InitialFlow StartupFlow() const {return flow_;}
    unsigned InitialChoice() const {return initialChoice_;}
    // Observable requests; their audio consumers own the speech, not timers.
    bool TakeSpottingRequest();
    bool TakeCompletionRequest();
    bool ReturningSpotting() const {return returningSpotting_;}
private:
    NativePursuitSoundTuning tuning_;
    std::uintptr_t primary_=0;
    unsigned changes_=0,nearby_=0;
    std::uint32_t attachedAt_=0,lastActive_=0,lowSpeedAt_=0,currentTick_=0;
    int mode_=1,phase_=2;
    float elapsed_=0;
    InitialFlow flow_=InitialFlow::Ready;
    unsigned flowCounter_=0,initialChoice_=6;
    bool spottingRequest_=false,completionRequest_=false,returningSpotting_=false,lowSpeed_=false;
    struct Voice {std::uintptr_t identity;int role;};
    std::vector<Voice> voices_;
    std::vector<int> pendingRoles_;
    std::uintptr_t selectedVoice_=0;
    bool AssignSpottingVoice(std::uintptr_t identity);
    void StepInitial(const NativePursuitSoundInput&);
};
} // namespace nfs::audio
