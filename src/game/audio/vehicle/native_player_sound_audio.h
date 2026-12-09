#pragma once
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include "game/car/vehicles/driving_sound_engine.h"
#include "game/car/vehicles/driving_sound_wheels.h"
#include <span>
#include <string>
namespace nfs::car {struct DrivingState;}
namespace nfs::audio {
class NativeSirenPlaybackAdapter;
class NativeMomentMixParameters;
struct NativePlayerSoundFrame {
    unsigned mode=0;
    unsigned speechRequest=0;
    int speechLevel=0;
    bool speechStreamPlaying=false;
    std::optional<int> shiftLimit;
    std::optional<car::DrivingSoundEngine> engine;
    std::optional<car::DrivingSoundWheels> wheels;
    std::optional<int> engineCompression;
    const NativeMomentMixParameters* common=nullptr;
    // MasterVolume's real transition delivery, not a second Speedbreaker clock.
    std::function<bool(bool,std::string&)> breaker;
};
// Player-car audio state owns Global/PhysicsSound publications and the actual
// BottomOut/cSTICH and Wheel/Skid/AEMS -> existing engine PCM lifetime.
class NativePlayerSoundAudio final {
public:
    NativePlayerSoundAudio();
    ~NativePlayerSoundAudio();
    bool Load(const std::filesystem::path&,const std::filesystem::path& skidBank,
              bool vehicleFlag,int cellCallLevel,std::string&);
    bool Attach(std::shared_ptr<NativeSirenPlaybackAdapter>,std::string&);
    void SetVolumes(std::span<const float,7>,unsigned spatialEnabled);
    void ChannelFlag(bool enable,unsigned bit);
    int CommonCameraLevel() const;
    bool Update(float seconds,const car::DrivingState&,const NativePlayerSoundFrame&,unsigned& azimuth,std::string&);
    // The real kind1 MAPOUTPUT result, in its original packed signed16 form.
    unsigned NitrousPitchCents() const;
    void Render(std::span<short>,unsigned sampleRate);
    void Pause(bool);
private:
    struct State;std::unique_ptr<State> state_;
};
}
