#pragma once

#include "game/audio/curves/interpolation_line.h"
#include "game/audio/vehicle/pitch_curve.h"
#include "game/audio/vehicle/vehicle_effect_services.h"
#include "game/math/calculation.h"

namespace nfs::audio {
// Borrowed live cells, resolved by the vehicle runtime. These are not the old
// pointer-bearing CarSfx/physics layouts.
struct VehicleSignalBody {
    const float* heading;
    const float* position;
    const float* velocity;
    const volatile float& extent;
    const volatile float& loudness;
    const volatile int& mode;
    const volatile int& sirenMarker;
    const volatile unsigned char& hornRequest;
    const volatile unsigned char& hornType;
};
struct VehicleSignalSource {
    VehicleSignalBody* volatile body;
    const volatile unsigned& key;
    const volatile unsigned char& active;
    const volatile float& clock;
    const volatile unsigned& stepWord;
};
enum class SignalVoiceKind { Siren, TrafficHorn };
// Allocation, resource naming/building, mixer submission and release are I/O.
// All timer, geometric and parameter calculations remain in the native owner.
class VehicleSignalServices {
   public:
    virtual void Name(SignalVoiceKind, void* owner) = 0;
    virtual VehicleEffectVoice* Allocate(SignalVoiceKind) = 0;
    virtual int Build(SignalVoiceKind, VehicleEffectVoice&) = 0;
    virtual void Fallback(SignalVoiceKind) = 0;
    virtual void Release(SignalVoiceKind, VehicleEffectVoice*) = 0;
    virtual void Abandon(SignalVoiceKind, VehicleEffectVoice*) = 0;
    virtual bool GateOpen() = 0;
    virtual void Submit(SignalVoiceKind, VehicleEffectVoice&) = 0;
    virtual ~VehicleSignalServices() = default;
};
struct VehicleSignalEnvironment {
    VehicleSignalServices& services;
    const PitchCurveTables& pitch;
    unsigned& randomState;
    const volatile unsigned& ticks;
    const volatile unsigned& masterMask;
    const volatile float& tickScale;
    const volatile float& distanceScale;
    // Actual first entries of the two listener lists, resolved by their owner.
    const float* volatile& leadingPosition;
    const float* volatile& secondPosition;
    VehicleSignalSource* const volatile* listeners;
    const volatile int& listenerCount;
    volatile float& lastHornStart;
    const volatile float& noticeRange;
    const volatile float& hornProbability;
    const volatile float& hornRestBias;
    const volatile float& hornDurationBias;
    const volatile unsigned char& raceMode;
    const volatile unsigned& alternateMode;
};
math::Calculation NearestSignalListenerDistance(const VehicleSignalEnvironment&,
                                                const float* point);
struct NativeSirenSound {
    unsigned char enabled{};
    int* levels{};
    unsigned* volatile packedParameters{};
    VehicleSignalSource* volatile car{};
    VehicleEffectVoice* volatile voice{};
    float timer{};
    unsigned char lowSpeed{};
    unsigned stamp{};
    int currentState{-1};
    int previousState{-1};
    VehicleSignalEnvironment& environment;

    void InitializeSfx();
    void UpdateActivation();
    int StepTimer(unsigned stepWord);
    void AdvanceState();
    void ReleaseVoice();
    void PublishParameters(VehicleEffectVoice* held);
    void Process();
};
struct NativeTrafficHornSound {
    int* levels{};
    unsigned* volatile packedParameters{};
    VehicleSignalSource* volatile car{};
    VehicleEffectVoice* volatile voice{};
    float duration{}, startedAt{}, restedAt{};
    unsigned char forced{}, active{}, allowed{};
    float nextAttempt{};
    InterpolationLine fade{};
    unsigned char fading{};
    VehicleSignalEnvironment& environment;

    void ReleaseVoice();
    void EndHonk();
    void FadeIfForced();
    void BeginHonk(const volatile unsigned& levelWord);
    unsigned char Notices(int index);
    void UpdateState(const volatile unsigned& stepWord);
    void UpdateParameters();
    void PublishLimit();
};
}  // namespace nfs::audio
