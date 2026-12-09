#pragma once

#include <cstddef>
#include "game/sim/activity.h"
#include "game/sim/vehicle_cache_interface.h"
#include "game/sim/cinematic_interfaces.h"
#include "game/message/queues/actionqueue.h"

namespace nfs::nis {

// Whole-object view with observed member interfaces and partial tree storage.
// NISActivity, as its methods read it, from the object base.
// Legacy aliases coexist with member views; unknown bytes remain unnamed.
// The constructor 0x006FD3A0 stores the vtables at +0x0, +0x8, +0x2C, +0x38, +0x48, +0x50, +0x58;
// a method that is a slot of a later table gets `this` that far above
// the base. The destructor 0x006FCE10 stores the same seven words, also as
// unsigned.
// 0x006FD620 allocates it with `push 0x410`.
struct NISActivitySceneEntries;
struct NISActivityLifecycleEntries;
struct NISActivityPlaybackEntries;
struct NISActivityDispatchEntries;
struct NISActivityStartEntries;
struct NISActivityCopEntries;
struct __attribute__((may_alias)) NISCarCell {
    void* volatile held;
    unsigned unknown04;
};
struct __attribute__((may_alias)) NISCarNode {
    NISCarNode* volatile left;
    NISCarNode* volatile parent;
    NISCarNode* volatile right;
    union { unsigned unknown0c; unsigned volatile key; };
    NISCarCell* volatile cell;
    unsigned char unknown14;
    unsigned char volatile isNil;
    unsigned char unknown16[2];
};
struct __attribute__((may_alias)) NISCarFindArguments {
    volatile unsigned* result;
    const volatile unsigned* key;
};
struct __attribute__((may_alias)) NISCarValue {
    unsigned volatile key;
    NISCarCell* volatile cell;
};
struct __attribute__((may_alias)) NISCarIndexArguments {
    const volatile unsigned* key;
};
struct __attribute__((may_alias)) NISCarInsertArguments {
    volatile unsigned* result;
    NISCarNode* hint;
    const volatile NISCarValue* value;
};
struct __attribute__((may_alias)) NISCarRangeArguments {
    volatile unsigned* result;
    NISCarNode* first;
    NISCarNode* last;
};
struct __attribute__((may_alias)) NISCarTree {
    unsigned unknown00;
    NISCarNode* volatile head;
    unsigned volatile count;

    void Destroy();
    void ClearNodes();
    volatile unsigned* RemoveRange(volatile unsigned* result, NISCarNode* first,
                                   NISCarNode* last);
    volatile unsigned* RemoveRangeIncoming(volatile NISCarRangeArguments* arguments);
    NISCarCell* volatile* Index(const volatile unsigned* key);
    NISCarCell* volatile* IndexIncoming(volatile NISCarIndexArguments* arguments);
    volatile unsigned* InsertWithHint(volatile unsigned* result, NISCarNode* hint,
                                      const volatile NISCarValue* value);
    volatile unsigned* InsertWithHintIncoming(volatile NISCarInsertArguments* arguments);
    volatile unsigned* Find(volatile unsigned* result, const volatile unsigned* key);
    volatile unsigned* FindIncoming(volatile NISCarFindArguments* arguments);
};
static_assert(sizeof(NISCarRangeArguments) == 12);
static_assert(offsetof(NISCarRangeArguments, first) == 4);
static_assert(offsetof(NISCarRangeArguments, last) == 8);
static_assert(sizeof(NISCarValue) == 8);
static_assert(sizeof(NISCarIndexArguments) == 4);
static_assert(sizeof(NISCarInsertArguments) == 12);
static_assert(offsetof(NISCarInsertArguments, hint) == 4);
static_assert(offsetof(NISCarInsertArguments, value) == 8);
static_assert(sizeof(NISCarCell) == 8);
static_assert(sizeof(NISCarNode) == 0x18);
static_assert(offsetof(NISCarNode, cell) == 0x10);
static_assert(offsetof(NISCarNode, isNil) == 0x15);
static_assert(sizeof(NISCarTree) == 0xc);
struct __attribute__((may_alias)) NISActivity {
    static const char* NativeTypeName();
    union {
        sim::SimActivity activity;
        struct {
            unsigned field_0;
            unsigned char pad_4[0x4];
            unsigned field_8;
            unsigned char pad_c[0x18];
            int field_24;
            unsigned char pad_28[0x4];
            unsigned field_2c;
            unsigned char pad_30[0x8];
            unsigned field_38;
            unsigned char pad_3c[0x4];
            unsigned char field_40;
            unsigned char pad_41[0x7];
        };
    };
    union { sim::CinematicInterface firstInterface; struct { unsigned field_48; void* field_4c; }; };
    union { sim::SequencerContextInterface secondInterface; struct { unsigned field_50; void* field_54; }; };
    union { sim::VehicleCacheInterface vehicleCache; struct { unsigned field_58; void* field_5c; }; };
    union { unsigned field_60; void* volatile task; };
    union { float field_64; unsigned volatile unknown64; float volatile elapsed; };
    union {
        unsigned char pad_68[0x290];
        struct { message::ActionQueue actions; union { unsigned volatile unknown2f4; unsigned volatile sceneState; }; };
    };
    union { void* field_2f8; unsigned volatile handler; };
    union { int field_2fc; int volatile kind; };
    union {
        struct {
            unsigned char pad_300[0x4];
            float field_304;
            float field_308;
        };
        float renderPosition[3];
        unsigned volatile renderPositionWords[3];
    };
    unsigned char pad_30c[0x4];
    union { float field_310; unsigned volatile startAngleWord; };
    union {
        unsigned char pad_314[0x88];
        struct {
            char sceneName[0x40];
            char secondarySceneName[0x40];
            union {
                unsigned char unknown394[8];
                struct { unsigned volatile loadedScene; union { unsigned unknown398; unsigned volatile animationKey; }; };
            };
        };
    };
    union { void* field_39c; void* volatile animation; };
    union { unsigned field_3a0; unsigned volatile animationHandle; };
    union { unsigned char pad_3a4[0x4]; unsigned volatile cameraTrack; };
    union { unsigned field_3a8; unsigned volatile savedDoorState; };
    union {
        NISCarTree cars;
        struct { unsigned char pad_3ac[4]; void* field_3b0; unsigned char pad_3b4[4]; };
    };
    union { void* field_3b8; void* volatile playback; };
    union {
        struct { float field_3bc; float field_3c0; float field_3c4; };
        float startPosition[3];
        unsigned volatile startPositionWords[3];
    };
    union {
        unsigned char pad_3c8[0xc];
        float cachedStartPosition[3];
        unsigned volatile cachedStartPositionWords[3];
    };
    union { unsigned char field_3d4; unsigned char volatile ready; };
    union { unsigned char field_3d5; unsigned char volatile noPause; };
    unsigned char pad_3d6[0x2];
    union { unsigned field_3d8; unsigned volatile useCachedStartPosition; };
    union { int field_3dc; unsigned volatile loadingFrames; };
    union { void* field_3e0; void* volatile scene; void* volatile timer; };
    union { unsigned char field_3e4; unsigned char volatile loadingScreenPending; };
    union { unsigned char pad_3e5[3]; struct { unsigned char volatile unknown3e5; unsigned char volatile unknown3e6; unsigned char volatile unknown3e7; }; };
    union { unsigned char field_3e8; unsigned char volatile skipRequiresFlag; };
    union { unsigned char field_3e9; unsigned char volatile limitSkipTime; };
    unsigned char pad_3ea[0xf];
    union { unsigned char field_3f9; unsigned char volatile skippedEarly; };
    unsigned char pad_3fa[0x2];
    union { float field_3fc; float volatile skipTimeLimit; };
    union { unsigned field_400; unsigned volatile savedRainUpdatesWord; };
    union {
        struct { union { unsigned char field_404; unsigned char volatile suppressPlayback; }; unsigned char pad_405[0xb]; };
        struct { unsigned char unknown404[4]; union { unsigned volatile unknown408; float volatile loadAfterTime; }; unsigned char unknown40c[4]; };
    };

    static NISActivity* Initialize(void* storage);
    static NISActivity* Create();
    void Destroy();
    NISActivity* Delete(unsigned flags);
    void Begin();
    void Start(int kind, const char* name, int track, unsigned char ready);
    void SpawnCopSet(int kind);
    void UpdatePlaying(float dt);
    bool Skip();
    void Finish();
    void UpdatePreloading();
    void UpdateLoading();
    void UpdateLoadingState();
    void OnMovieComplete();
    void HandleInput(void* player);
    bool OnTask(void* task, float dt);
    void RemoveCar(void* car);
    void KeepCar(unsigned key, void* car);
    void* FindHeldCar(const volatile unsigned& key);
    unsigned HasNoCarIdentity(void* const volatile& wanted);
    void ResumeCars();
    void LatchReady();
    unsigned char DispatchEvent(void* event, void* target);
    bool AreCarsReady();
    void Unload();
    void UnloadIfPlaying();

    // Native playback-control entries receive firstInterface at object +0x48.
    // Each whole operation retains its callback-specific held/fresh reads.
    static void NFS_THISCALL PulsePlayback(void* self);
    static void NFS_THISCALL SuppressPlayback(sim::CinematicInterface* receiver);
    static void NFS_THISCALL AllowPlayback(sim::CinematicInterface* receiver);
    static void NFS_THISCALL NamePlayback(void* self, const char* text);

    void SetStartLocation(const float* position, float angle);
    void SetStartLocationInRenderCoords(const float* position, unsigned angle);
    float* GetStartLocation();
    bool GetNISStartLocation(float* out);
    float* GetRaceStartLocation();
    void SetSceneName(const char* name);
    void SetSecondarySceneName(const char* name);
    void* GetSceneOrFallback();

private:
    friend struct NISActivitySceneEntries;
    friend struct NISActivityLifecycleEntries;
    friend struct NISActivityPlaybackEntries;
    friend struct NISActivityDispatchEntries;
    friend struct NISActivityStartEntries;
    friend struct NISActivityCopEntries;
    void SpawnCopSetArgument(volatile unsigned& kind);
    void StartArguments(const volatile unsigned& kind, const char* name,
                        volatile int& track, const volatile unsigned& ready);
    unsigned char DispatchEventArguments(volatile unsigned& eventWord,
                                         void* const volatile& targetWord);
    void UpdatePlayingArgument(volatile unsigned& dtWord);
    void HandleInputArgument(volatile unsigned& playerWord);
    bool OnTaskArguments(void* task, const volatile unsigned& dtWord);
    void RemoveCarArgument(void* const volatile& car);
    void KeepCarArguments(volatile unsigned& key, volatile unsigned& carWord);
    void LeavePlayback();
    struct Lifetime {
        NISActivity* object;
        void* volatile event;
        volatile int stage;
        bool constructing;
    };
    static void PublishTables(NISActivity& object);
    static void ConstructMembers(void* payload);
    static void DestroyMembers(void* payload);
    static void ReleaseCredit(void* payload);
    static void ReleaseRemaining(void* payload);
    void RemoveNamedCars();
    void ReleaseCarCells();
    NISActivity* DeleteArgument(const volatile unsigned& flags);
    void SetStartLocationArgument(const float* position,
                                  const volatile unsigned& angle);
    void SetRenderStartLocationArgument(const float* position,
                                       const volatile unsigned& angle,
                                       volatile unsigned& positionWord);
    bool GetNISStartLocationArgument(float* const volatile& out);
};

static_assert(offsetof(NISActivity, field_0) == 0x0);
static_assert(offsetof(NISActivity, field_8) == 0x8);
static_assert(offsetof(NISActivity, field_24) == 0x24);
static_assert(offsetof(NISActivity, field_2c) == 0x2c);
static_assert(offsetof(NISActivity, field_38) == 0x38);
static_assert(offsetof(NISActivity, field_40) == 0x40);
static_assert(offsetof(NISActivity, field_48) == 0x48);
static_assert(offsetof(NISActivity, field_4c) == 0x4c);
static_assert(offsetof(NISActivity, field_50) == 0x50);
static_assert(offsetof(NISActivity, field_54) == 0x54);
static_assert(offsetof(NISActivity, field_58) == 0x58);
static_assert(offsetof(NISActivity, field_5c) == 0x5c);
static_assert(offsetof(NISActivity, field_60) == 0x60);
static_assert(offsetof(NISActivity, field_64) == 0x64);
static_assert(offsetof(NISActivity, field_2f8) == 0x2f8);
static_assert(offsetof(NISActivity, field_2fc) == 0x2fc);
static_assert(offsetof(NISActivity, field_304) == 0x304);
static_assert(offsetof(NISActivity, field_308) == 0x308);
static_assert(offsetof(NISActivity, field_310) == 0x310);
static_assert(offsetof(NISActivity, field_39c) == 0x39c);
static_assert(offsetof(NISActivity, field_3a0) == 0x3a0);
static_assert(offsetof(NISActivity, field_3a8) == 0x3a8);
static_assert(offsetof(NISActivity, field_3b0) == 0x3b0);
static_assert(offsetof(NISActivity, field_3b8) == 0x3b8);
static_assert(offsetof(NISActivity, field_3bc) == 0x3bc);
static_assert(offsetof(NISActivity, field_3c0) == 0x3c0);
static_assert(offsetof(NISActivity, field_3c4) == 0x3c4);
static_assert(offsetof(NISActivity, field_3d4) == 0x3d4);
static_assert(offsetof(NISActivity, field_3d5) == 0x3d5);
static_assert(offsetof(NISActivity, field_3d8) == 0x3d8);
static_assert(offsetof(NISActivity, field_3dc) == 0x3dc);
static_assert(offsetof(NISActivity, field_3e0) == 0x3e0);
static_assert(offsetof(NISActivity, field_3e4) == 0x3e4);
static_assert(offsetof(NISActivity, field_3e8) == 0x3e8);
static_assert(offsetof(NISActivity, field_3e9) == 0x3e9);
static_assert(offsetof(NISActivity, field_3f9) == 0x3f9);
static_assert(offsetof(NISActivity, field_3fc) == 0x3fc);
static_assert(offsetof(NISActivity, field_400) == 0x400);
static_assert(offsetof(NISActivity, field_404) == 0x404);
static_assert(sizeof(NISActivity) == 0x410);
static_assert(offsetof(NISActivity, activity) == 0);
static_assert(offsetof(NISActivity, firstInterface) == 0x48);
static_assert(offsetof(NISActivity, secondInterface) == 0x50);
static_assert(offsetof(NISActivity, vehicleCache) == 0x58);
static_assert(offsetof(NISActivity, actions) == 0x68);
static_assert(offsetof(NISActivity, unknown2f4) == 0x2f4);
static_assert(offsetof(NISActivity, cars) == 0x3ac);
static_assert(offsetof(NISActivity, unknown408) == 0x408);
static_assert(offsetof(NISActivity, renderPosition) == 0x300);
static_assert(offsetof(NISActivity, sceneName) == 0x314);
static_assert(offsetof(NISActivity, secondarySceneName) == 0x354);
static_assert(offsetof(NISActivity, startPosition) == 0x3bc);
static_assert(offsetof(NISActivity, scene) == 0x3e0);
static_assert(offsetof(NISActivity, loadedScene) == 0x394);
static_assert(offsetof(NISActivity, cameraTrack) == 0x3a4);
static_assert(offsetof(NISActivity, cachedStartPosition) == 0x3c8);
static_assert(offsetof(NISActivity, useCachedStartPosition) == 0x3d8);

}  // namespace nfs::nis
