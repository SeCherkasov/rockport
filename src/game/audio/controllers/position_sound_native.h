#pragma once
#include "game/audio/state/listener_vectors.h"
namespace nfs::audio {
// These are live process views. Resource ownership and factory lifetime belong
// to the controller owner; no serialized pointer words are widened here.
struct PositionSoundServices {
    virtual bool HasLiveEntry(unsigned segment) = 0;
    virtual ~PositionSoundServices() = default;
};
struct PositionSoundScratch {
    float point[2];
    const float* volatile reference;
    const float* volatile axis;
    volatile unsigned heading;
};
struct PositionSoundEnvironment {
    PositionSoundServices& services;
    const volatile unsigned& requestedMask;
    volatile unsigned& mode;
    const volatile int& secondaryListener;
    const ListenerVectorStorage& vectors;
    const ListenerProjectionStorage& projections;
    const ListenerReferenceStorage& references;
    const ListenerPlanarPositions& carPositions;
    const float (*firstAuxiliary)[4];
    const float (*secondAuxiliary)[4];
    const float (*firstMarkers)[4];
    PositionSoundScratch& scratch;
};
struct ObjectPositionSoundController {
    volatile unsigned* volatile output;
    const float* volatile position;
    const void* volatile controlSource;
    const float* volatile referencePosition;
    volatile float firstDistance, previousFirstDistance;
    volatile float secondDistance, previousSecondDistance;
    volatile unsigned segment;
    // The original constructor does not initialize these four cells. The
    // borrowed runtime must supply their actual state before doppler reads it.
    volatile float firstLength, previousFirstLength;
    volatile float secondLength, previousSecondLength;
    void Update(PositionSoundEnvironment&, const volatile unsigned& elapsedWord);
    void UpdateDistances(PositionSoundEnvironment&);
    void UpdateDoppler(PositionSoundEnvironment&);
    void SelectNearer(PositionSoundEnvironment&, volatile unsigned& tagWord);
};
struct RearPositionSourceState { float direction[3]; float origin[3]; };
struct RearPositionSourceOwner {
    volatile int referenceIndex;
    const RearPositionSourceState* volatile state;
};
struct RearPositionSoundController {
    ObjectPositionSoundController base;
    const RearPositionSourceOwner* volatile owner;
    const volatile int* volatile shape;
    float rearPoint[3];
    void Update(PositionSoundEnvironment&, const volatile unsigned& elapsedWord);
};
} // namespace nfs::audio
