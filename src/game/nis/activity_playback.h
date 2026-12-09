#pragma once
#include "game/anim/scenes/scene_playback.h"

namespace nfs::nis {
struct ActivityPlaybackTimer {
    volatile float elapsed;
    volatile float limit;
};
struct ActivityPlayback;
struct ActivityPlaybackCalls {
    unsigned char (*screenFaded)(ActivityPlayback&);
    void* (*allocate)(ActivityPlayback&, unsigned size);
    void (*release)(ActivityPlayback&, void*, unsigned size);
    // 0: fade hash 0161A918, 1: screen (11,0), 2: loading complete,
    // 3: named-scene transition, 4: skipped playback (0).
    void (*event)(ActivityPlayback&, void*, unsigned kind, const char* name);
    void (*leave)(ActivityPlayback&);
    void (*finished)(ActivityPlayback&);
    int (*nameLength)(const char*);
};
struct ActivityStep {
    volatile unsigned timeWord;
    void* volatile allocationCredit{};
};
struct ActivityPlayback {
    void* owner;
    const ActivityPlaybackCalls* volatile calls;
    volatile unsigned char& suppressPlayback;
    volatile float& elapsed;
    volatile unsigned char& loadingScreenPending;
    ActivityPlaybackTimer* volatile timer;
    anim::ScenePlayback* volatile animation;
    const char* volatile secondarySceneName;
    volatile unsigned& sceneState;
    const volatile int& iceCount;
    const volatile int& finishEnabled;
};
void UpdateActivityPlayback(ActivityPlayback&, ActivityStep&);
struct ActivitySkip {
    ActivityPlayback& activity;
    const volatile unsigned char& requiresFlag;
    const volatile unsigned& skipEnabled;
    const volatile int& kind;
    const volatile unsigned char& limited;
    const volatile float& timeLimit;
    volatile unsigned char& skippedEarly;
    void* volatile playback;
    const volatile unsigned& clock;
    void (*stop)(void*, unsigned clock, unsigned first, unsigned second);
    void (*stopMovie)();
    void* (*module)(unsigned);
    void (*finishModule)(void*);
    void (*finishCamera)();
    void (*seekEnd)(anim::ScenePlayback&);
};
bool SkipActivityPlayback(ActivitySkip&);
}  // namespace nfs::nis
