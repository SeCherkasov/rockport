#pragma once
#include <memory>
#include <string>
namespace nfs::attrib {struct NativeAttributeAccess;class NativeDrivingAttributes;}
namespace nfs::car {struct DrivingState;struct DrivingControls;struct DrivingSoundEngine;}
namespace nfs::audio {
// Player SFXCTL_Physics -> SFXCTL_Shifting -> SFXCTL_Engine publication order.
// This owner controls the existing engine PCM; it does not allocate a dummy voice.
class NativePlayerEngineAudio final {
public:
    NativePlayerEngineAudio();
    ~NativePlayerEngineAudio();
    bool Load(const attrib::NativeAttributeAccess&,unsigned vehicleKey,
              const attrib::NativeDrivingAttributes* live,std::string&);
    bool Update(float seconds,const car::DrivingState&,const car::DrivingSoundEngine&,
                const car::DrivingControls&,std::string&,float compression=0);
    float Rpm() const;
    float PhysicalRpm() const;
    int Volume() const;
    int EnteredState() const;
    float Torque() const;
    unsigned PreviousRpm() const;
    int ShiftLimit() const;
    int ShiftState() const;
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
