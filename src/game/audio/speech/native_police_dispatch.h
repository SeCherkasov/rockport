#pragma once
#include "game/audio/speech/native_speech_bank.h"
#include "game/attrib/images/native_attribute_access.h"
#include <deque>
#include <optional>
namespace nfs::audio {
struct NativePoliceDispatchInput {
    float heat=0,countdown=0;
    int phase=2,street=0;
    std::array<float,3> heading{};
    bool pursuitRace=false,dday=false;
    bool highIntensity=false;
};
// Frontend owns the seed counter across FE/IG speech-bank changes. A race
// borrows this runtime; neither a singleton nor an independently timed call.
class NativePoliceDispatch final {
public:
    void EnterFrontend();
    void CancelDriving();
    bool EnterDriving(const std::filesystem::path&,std::string&);
    bool TaskDue(unsigned worldTicks) const;
    bool Observe(unsigned worldTicks,const NativePoliceDispatchInput&,std::string&);
    bool Pump(unsigned worldTicks,bool paused,float gain,
              const attrib::NativeAttributeAccess&,std::string&);
    bool HasPendingAudio() const { return activeId_!=0 || !queue_.empty(); }
    unsigned CurrentRequest() const {return activeId_;}
    int RequestLevel() const {return requestLevel_;}
    bool StreamPlaying() const {return player_.IsPlaying();}
    unsigned TakeStatus();
    void Acknowledge(unsigned status,bool applied);
private:
    struct Job {std::string event;std::vector<unsigned> masks;};
    bool Begin(Job,const attrib::NativeAttributeAccess&,std::string&);
    bool LoadBank(std::string&);
    NativeSpeechRandom random_;
    NativeSpeechBank bank_;
    std::filesystem::path root_;
    NativeNisCountdownAudio player_;
    std::deque<Job> queue_;
    std::vector<unsigned> statuses_;
    unsigned activeId_=0,statusAt_=0,nextTask_=0,directionAt_=0;
    float retention_=0;
    int requestLevel_=0;
    bool initialized_=false,bankLoaded_=false;
    bool driving_=false,taskReady_=false,reportApplied_=false,reportQueued_=false,statusRaised_=false;
    int direction_=0,lastStreet_=0,acceptedStreet_=0;
    unsigned acceptedDirection_=0;
    std::array<float,3> smoothed_{};
};
}
