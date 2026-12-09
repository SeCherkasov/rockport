#pragma once
#include "game/audio/vehicle/native_siren_graph.h"
#include <array>
#include <memory>
#include <span>
#include <string>
namespace nfs::car {struct DrivingState;struct DrivingSoundWheels;}
namespace nfs::audio {
// Actual player FX_SKID record, physical controller, AEMS and PCM lifetime.
class NativeSkidAudio final {
public:
    NativeSkidAudio();
    ~NativeSkidAudio();
    bool Load(const std::filesystem::path& bank,const std::filesystem::path& policy,std::string&);
    void UpdateSource(const car::DrivingState&,const car::DrivingSoundWheels&);
    void SetPacked(std::span<const unsigned,16>);
    void SetSpatialEnabled(bool);
    std::array<int,4> Outputs() const;
    void Advance(const NativeSirenGraph::Random&);
    void Render(std::span<short>,unsigned rate);
    void Pause(bool);
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
