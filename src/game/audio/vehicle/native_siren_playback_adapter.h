#pragma once
#include "game/audio/vehicle/vehicle_signal_native.h"
#include <array>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
namespace nfs::car {struct DrivingState;}
namespace nfs::audio {
// I/O owner for NativeSirenSound, including the native stereo pan tables.
class NativeSirenPlaybackAdapter final:public VehicleSignalServices {
public:
    using Random=std::function<unsigned()>;
    using CarPositionQuery=std::function<std::optional<std::array<unsigned,16>>(const car::DrivingState&)>;
    using GameRandomQuery=std::function<unsigned(unsigned)>;
    using GameRandomStateQuery=std::function<void(const std::function<void(unsigned*,float)>&)>;
    NativeSirenPlaybackAdapter(std::filesystem::path bank,Random random,
                              float audioUpdateMilliseconds);
    ~NativeSirenPlaybackAdapter();
    void Name(SignalVoiceKind,void*)override;
    VehicleEffectVoice* Allocate(SignalVoiceKind)override;
    int Build(SignalVoiceKind,VehicleEffectVoice&)override;
    void Fallback(SignalVoiceKind)override;
    void Release(SignalVoiceKind,VehicleEffectVoice*)override;
    void Abandon(SignalVoiceKind,VehicleEffectVoice*)override;
    bool GateOpen()override{return true;}
    void Submit(SignalVoiceKind,VehicleEffectVoice&)override;
    // Adds voices to the existing native engine stream; no second device.
    void Render(std::span<std::int16_t> stereo,unsigned sampleRate,float gain);
    std::string Failure()const;
    void SetCarPositionQuery(CarPositionQuery);
    std::optional<std::array<unsigned,16>> CarPosition(const car::DrivingState&)const;
    void SetRearPositionQuery(CarPositionQuery);
    std::optional<std::array<unsigned,16>> RearPosition(const car::DrivingState&)const;
    void SetGameRandomStateQuery(GameRandomStateQuery);
    bool WithGameRandomState(const std::function<void(unsigned*,float)>&)const;
    std::optional<unsigned> AudioRandom()const;
    void SetGameRandomQuery(GameRandomQuery);
    std::optional<unsigned> GameRandomBelow(unsigned)const;
private:
    struct State;std::unique_ptr<State> state_;
};
}
