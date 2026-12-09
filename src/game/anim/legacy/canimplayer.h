#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/anim/player/scene_ring.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
struct CAnimScene;
struct CAnimWorldScene;
struct PlayerEntries;

// A scene ring and a separately owned world scene.
struct __attribute__((may_alias)) CAnimPlayer {
    union { void* field_00; void** volatile table; };
    union {
        struct {
            union { void* field_04; void* volatile firstSceneLink; };
            union { void* field_08; void* volatile lastSceneLink; };
        };
        AnimSceneRing scenes;
    };
    union { void* field_0C; void* volatile worldScene; CAnimWorldScene* volatile typedWorldScene; };

    CAnimPlayer* Initialize();
    CAnimScene* FindAnimScene(unsigned key);
    void* GetWorldAnimScene() const;
    bool AnyPlaying();
    int InProgress(unsigned key);
    bool ApplyToScene(unsigned key, unsigned value);
    void DestroyScene(unsigned key);
    bool Play(unsigned key);
    bool Stop(unsigned key, unsigned notify);
    unsigned CreateByKey(unsigned key, unsigned flags, unsigned first, unsigned second);
    unsigned CreateAndPlay(unsigned key, unsigned flags, unsigned first, unsigned second);
    void InitializeWorldScene();
    static void NFS_THISCALL BeginOnlinePause(CAnimPlayer* player);
    static void NFS_THISCALL EndOnlinePause(CAnimPlayer* player);
    static unsigned StartWorldAnimations();
    // Native first gate replaces only AL of the incoming EAX, CDECL0/RET0.
    static unsigned StartWorldAnimationsEntry() __attribute__((naked, noipa));
    void Kill(unsigned release, unsigned keep);
    void Update(float delta);
    bool Unload(unsigned key);
    bool Load(unsigned key, unsigned track, unsigned mode);
    bool IsSceneLoaded(unsigned key);
    static unsigned LoadArguments(volatile unsigned* words);
    static unsigned FindLoadedScene(unsigned key);
    bool RetireScenes(unsigned char destroy);
    void* Destroy();

private:
    static unsigned StartWorldAnimationsIncoming(unsigned incoming)
        __attribute__((noipa, force_align_arg_pointer));
    friend struct PlayerEntries;
    CAnimScene* FindSceneArgument(const volatile unsigned& key);
    int InProgressArgument(volatile unsigned& key);
    bool ApplyArguments(const volatile unsigned* words);
    bool StopArguments(const volatile unsigned* words);
    unsigned CreateArguments(const volatile unsigned* words, bool play);
    bool PrepareKill();
    void KillArguments(const volatile unsigned* words);
    void UpdateArgument(const volatile unsigned& delta);
    static bool UnloadArgument(const volatile unsigned& key);
    unsigned RetireScenesArgument(const volatile unsigned char& destroy);
    CAnimPlayer* DeleteArgument(const volatile unsigned& flags);
};
static_assert(sizeof(CAnimPlayer) == 0x10);
static_assert(offsetof(CAnimPlayer, scenes) == 4);
static_assert(offsetof(CAnimPlayer, table) == 0);
static_assert(offsetof(CAnimPlayer, firstSceneLink) == 4);
static_assert(offsetof(CAnimPlayer, lastSceneLink) == 8);
static_assert(offsetof(CAnimPlayer, worldScene) == 0xc);
static_assert(offsetof(CAnimPlayer, field_00) == 0);
static_assert(offsetof(CAnimPlayer, field_04) == 4);
static_assert(offsetof(CAnimPlayer, field_08) == 8);
static_assert(offsetof(CAnimPlayer, field_0C) == 0xc);

extern CAnimPlayer worldAnimationPlayer __asm__("worldAnimationPlayer");

inline CAnimPlayer& WorldAnimationPlayer() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<CAnimPlayer*>(0x0090DAC4u);
#else
    return worldAnimationPlayer;
#endif
}

}  // namespace nfs::anim

namespace nfs::copy::raw {
extern unsigned char worldAnimationPlayer[] __asm__("worldAnimationPlayer");
}

namespace nfs::copy::at {
inline constexpr unsigned worldAnimationPlayer = 0x0090DAC4u;
}
