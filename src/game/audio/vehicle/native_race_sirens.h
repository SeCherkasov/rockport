#pragma once
#include <array>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
namespace nfs::ai {class NativePolicePopulation;}
namespace nfs::car {struct DrivingState;}
namespace nfs::camera {class NativeDrivingCamera;}
namespace nfs::audio {
class NativeSirenPlaybackAdapter;
class NativeRaceSirens final {
public:
    NativeRaceSirens();~NativeRaceSirens();
    bool Load(const std::filesystem::path& root,std::string& error);
    std::array<unsigned,16> MomentPosition(const float source[3]);
    std::array<unsigned,16> HelicopterPosition(const float source[3],const float velocity[3],float seconds);
    void SetVolumes(std::span<const float,7>);
    void Update(float seconds,const ai::NativePolicePopulation&,const car::DrivingState& player,const camera::NativeDrivingCamera&);
    std::shared_ptr<NativeSirenPlaybackAdapter> Playback()const;
private:
    struct State;std::unique_ptr<State> state_;
};
}
