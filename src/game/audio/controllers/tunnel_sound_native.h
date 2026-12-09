#pragma once

#include "game/audio/controllers/tunnel_reverb_presets.h"
#include "game/audio/curves/interpolation_line.h"
#include "game/audio/curves/range_curve.h"
#include "game/audio/vehicle/vehicle_signal_native.h"
#include "game/world/collision/world_queries.h"

namespace nfs::audio {
// PublishMixerOutputs4B5690: the first four mixer outputs depend only on
// the selected authored tunnel kind. Shared by the controller and mix registry.
inline unsigned TunnelKindOutputChannel(int kind) {
    return kind>=4&&kind<=5?1:kind==7?2:0;
}
inline void PublishTunnelKindOutputs(int* output,bool inTunnel,int kind) {
    for(unsigned i=0;i<4;++i)output[i]=0;
    if(!inTunnel)return;
    output[TunnelKindOutputChannel(kind)]=32767;
    output[3]=32767;
}
struct NativeTunnelZone {
    const volatile float& height;
    const volatile unsigned short& flags;
    void* identity;
};
struct NativeDriveByEvent {
    int kind;
    VehicleSignalSource* source;
    float speed;
    unsigned place[3];
    // The old event's type word is a zone pointer for an approach event.
    NativeTunnelZone* type;
};
class TunnelSoundServices {
   public:
    virtual NativeTunnelZone* FindZone(const float*, int row,
                                       NativeTunnelZone* previous) = 0;
    virtual void Announce(unsigned inTunnel) = 0;
    virtual bool HasReverbAccessor() = 0;
    virtual void CaptureReverb(unsigned x, unsigned y) = 0;
    virtual unsigned ReverbWord(int index) = 0;
    virtual bool HasManager() = 0;
    virtual void FindSource(unsigned key) = 0;
    // Post returns the recipient of the original second dispatch.
    virtual void* Post(NativeDriveByEvent&) = 0;
    virtual void Deliver(void* recipient, NativeDriveByEvent&) = 0;
    virtual ~TunnelSoundServices() = default;
};
struct TunnelSoundEnvironment {
    TunnelSoundServices& services;
    const tunneldetail::TunnelReverbPreset* presets;
    const int* reverbMapping;
    RangeCurve& speedCurve;
    const world::WorldQueryScene& world;
    const volatile int& listenerCount;
    const float* listenerPosition;
    volatile unsigned& currentTunnelKind;
    const volatile int& worldMode;
    const volatile float& probeScale;
    const volatile float& occlusionReset;
    const volatile float& occlusionLimit;
    const volatile float& approachStep;
    const volatile float& mixerScale;
    const volatile float& millisecondsScale;
};
struct NativeTunnelSoundController {
    int* output{};
    VehicleSignalSource* volatile owner{};
    VehicleSignalSource* volatile car{};
    unsigned char sourceKind{}, inTunnel{}, publishedInTunnel{};
    float occlusionTimer{};
    unsigned char occluded{};
    int driveByKind{}, tunnelKind{};
    unsigned char approachEvent{};
    float eventPosition[3]{};
    float approachGain{}, approachCooldown{};
    NativeTunnelZone* approachZone{};
    unsigned char exitEvent{};
    float exitGain{}, exitCooldown{};
    NativeTunnelZone* exitZone{};
    unsigned char wasInterpolating{};
    int previousReverbIndex{}, reverbIndex{};
    InterpolationLine transition{};
    unsigned char transitionRequested{}, transitionPending{}, transitionEvent{},
        announceTransition{};
    int reverbType{};
    float reverbShift{};
    unsigned requestedReverbType{};
    float currentLevels[4]{}, targetLevels[4]{};
    int scaledLevels[4]{};
    unsigned char ditherPhase{};
    TunnelSoundEnvironment& environment;

    void RefreshSource();
    NativeTunnelZone* FindTunnel(const float*, int row);
    void PublishMixerOutputs();
    void SetReverbShift(int);
    void RequestReverb(unsigned type, int shift);
    void UpdateReverb();
    void UpdateTunnelState();
    void UpdateDriveBy(float step);
    void UpdateReflection(unsigned stepWord);
    void UpdateOcclusion(float elapsed);
    void Update(const volatile unsigned& stepWord);
};
}  // namespace nfs::audio
