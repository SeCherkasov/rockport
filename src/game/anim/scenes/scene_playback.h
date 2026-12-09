#pragma once
#include "game/math/calculation.h"
#include "game/math/transforms/transform.h"

namespace nfs::anim {
struct CAnimCtrl;
struct ScenePlayback;
struct PlaybackEntity {
    PlaybackEntity* volatile next{};
    PlaybackEntity* volatile previous{};
    void* owner{};
    void (*update)(void*, unsigned){};
    void (*seek)(void*, unsigned){};
};
struct PlaybackCar {
    CAnimCtrl* volatile controller{};
    void* volatile car{};
    unsigned volatile placementCount{};
    int volatile number{-1};
};
struct ScenePlaybackCalls {
    bool (*active)(ScenePlayback&);
    math::Calculation (*length)(ScenePlayback&);
    math::Calculation (*position)(ScenePlayback&);
    unsigned char (*advance)(ScenePlayback&);
    const volatile unsigned* (*property)(ScenePlayback&, unsigned);
    void (*unbindCars)(ScenePlayback&);
    unsigned char (*height)(ScenePlayback&, const float*, float*);
    void* (*carInterface)(void*);
    unsigned char (*place)(void*, const float*, unsigned, unsigned);
    // Optional owned native channels consume the same property-gated request.
    void (*updateCars)(ScenePlayback&,unsigned) = nullptr;
};
// Borrowed state and full native pointers. The entity sentinel belongs to the
// scene owner; callbacks may change its links and the live car slots.
struct ScenePlayback {
    void* owner{};
    ScenePlaybackCalls calls;
    PlaybackEntity& entities;
    PlaybackCar* cars;
    unsigned carCount;
    volatile int& playbackState;
    volatile unsigned& elapsedWord;
    volatile unsigned& previousStepWord;
    volatile float& endTime;
    volatile unsigned char& pendingStart;
    const volatile int& definitionState;
    const math::Matrix4& initialMatrix;
    const math::Matrix4& offsetMatrix;
};
struct ScenePlaybackRange {
    const volatile int& firstFrame;
    const volatile int& lastFrame;
    volatile float& startTime;
    volatile float& endTime;
    volatile unsigned char& bound;
    volatile unsigned char& pendingStart;
    void* owner;
    void (*bindCars)(void*);
};
void PublishSceneFrameRange(ScenePlaybackRange&);
bool BindScenePlaybackRange(ScenePlaybackRange&);
void UpdateSceneTime(ScenePlayback&, const volatile unsigned&);
void UpdateSceneCars(ScenePlayback&, const volatile unsigned&);
void PlaceSceneCar(ScenePlayback&, const volatile unsigned& index, CAnimCtrl&,
                   const volatile unsigned& timeWord);
void ReleaseSceneCars(ScenePlayback&, const volatile unsigned&);
void SeekSceneTime(ScenePlayback&, const volatile unsigned&);
}  // namespace nfs::anim
