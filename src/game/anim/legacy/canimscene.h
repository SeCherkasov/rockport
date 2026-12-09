#pragma once

#include <cstddef>
#include "core/original.h"

#include "game/anim/legacy/canimplayer.h"
#include "game/math/transforms/transform.h"

namespace nfs::anim {

// CAnimScene, as its methods read it. Offsets are from the bodies at
// 0x00447950, 0x0044AE10, 0x0044E750, 0x0044EA30, 0x0044FBB0, 0x0044FD60,
// 0x0044FE60, 0x004507C0, 0x00450C30. The factory allocates 0x120 bytes;
// the final word remains unnamed.
// The fields +0x28, +0x110 are read by the bodies at 0x0044D0C0, 0x0044E710
// (this-flow attribution).
struct ScenePlaybackEntries;
struct SceneLifecycleEntries;
struct SceneStateEntries;
struct SceneCarEntries;
struct SceneQueryEntries;
struct __attribute__((may_alias)) ScenePropertyLink {
    ScenePropertyLink* volatile next;
    ScenePropertyLink* volatile previous;
};
struct __attribute__((may_alias)) SceneProperty {
    void** volatile table;
    ScenePropertyLink link;
    void* volatile key;
    unsigned volatile value;
};
struct __attribute__((may_alias)) SceneEntityLink {
    SceneEntityLink* volatile next;
    SceneEntityLink* volatile previous;
    void* volatile entity;
};

struct __attribute__((may_alias)) CAnimScene {
    union { void* field_0; void** volatile table; };
    void* field_4;
    void* field_8;
    union { unsigned field_c; unsigned volatile ticket; };
    union { void* field_10; void* volatile record; };
    union { void* field_14; SceneEntityLink* volatile firstEntity; };
    union { unsigned char* field_18; SceneEntityLink* volatile lastEntity; };
    union { int field_1c; int volatile playbackState; };
    union { float field_20; float volatile elapsedTime; unsigned volatile elapsedTimeWord; };
    union { float field_24; float volatile previousStep; unsigned volatile previousStepWord; };
    union { float field_28; float volatile startTime; unsigned volatile startTimeWord; };
    union { float field_2c; float volatile endTime; unsigned volatile endTimeWord; };
    union { void* field_30; void* volatile propertyFirst; ScenePropertyLink* volatile firstProperty; };
    union { void* field_34; void* volatile propertyLast; ScenePropertyLink* volatile lastProperty; };
    union { unsigned char field_38; unsigned char volatile bound; };
    unsigned char pad_39[0x3];
    union { unsigned field_3c; unsigned volatile configuration; };
    union { unsigned char field_40; unsigned char volatile pendingStart; };
    unsigned char pad_41[0xf];
    union {
        struct {
            unsigned field_50;
            unsigned field_54;
            unsigned field_58;
            unsigned field_5c;
            unsigned field_60;
            unsigned field_64;
            unsigned field_68;
            unsigned field_6c;
            unsigned field_70;
            unsigned field_74;
            unsigned field_78;
            unsigned field_7c;
            unsigned field_80;
            unsigned field_84;
            unsigned field_88;
            unsigned field_8c;
        };
        math::Matrix4 initialMatrix;
        unsigned volatile initialMatrixWords[16];
    };
    union {
        struct {
            unsigned field_90;
            unsigned field_94;
            unsigned field_98;
            unsigned field_9c;
            unsigned field_a0;
            unsigned field_a4;
            unsigned field_a8;
            unsigned field_ac;
            unsigned field_b0;
            unsigned field_b4;
            unsigned field_b8;
            unsigned field_bc;
            unsigned field_c0;
            unsigned field_c4;
            unsigned field_c8;
            unsigned field_cc;
        };
        math::Matrix4 offsetMatrix;
        unsigned volatile offsetMatrixWords[16];
    };
    union {
        struct {
            unsigned field_d0;
            unsigned field_d4;
            unsigned field_d8;
            unsigned field_dc;
            unsigned field_e0;
            unsigned field_e4;
            unsigned field_e8;
            unsigned field_ec;
            unsigned field_f0;
            unsigned field_f4;
            unsigned field_f8;
            unsigned field_fc;
            unsigned field_100;
            unsigned field_104;
            unsigned field_108;
            unsigned field_10c;
        };
        math::Matrix4 combinedMatrix;
        unsigned volatile combinedMatrixWords[16];
    };
    union { unsigned field_110; void* volatile spaceNode; };
    union { unsigned field_114; unsigned volatile firstArgument; };
    union { unsigned field_118; unsigned volatile secondArgument; };
    unsigned unknown11c;

    void Initialize(void* source, unsigned flags, unsigned first, unsigned second);
    bool Configure();
    void Destroy();
    void RenderEffects(unsigned view, unsigned flags);
    void ClearAnimEntities();
    bool UnBind();
    bool Stop();
    bool HasActivePlayback() const;
    bool Pause();
    void StartPlayback();
    static unsigned NFS_THISCALL StartPlaybackEntry(CAnimScene*);
    static math::Matrix4* NFS_THISCALL CombinedMatrixEntry(CAnimScene*);
    unsigned SeekToEnd();
    unsigned GetSceneKind() const;
    void CopyElapsedTimeWord(unsigned* output) const;
    unsigned GetName(char* output);
    void SetState(unsigned wanted);
    bool Unload();
    SceneProperty* FindProperty(void* key);
    // Found entries return their block; inserted entries return the link at +4.
    void* FindOrAddProperty(void* key, unsigned kind);
    // Time is transported as its raw floating-point word.
    void SetTime(unsigned timeWord);
    bool IsPaused() const;
    unsigned GetConfiguration() const;
    unsigned char IsStartPending() const;
    float GetElapsedTime() const;
    float GetStartTime() const;
    float GetEndTime() const;
    static unsigned CreateFor(CAnimPlayer& player, void* source, unsigned flags,
                              unsigned first, unsigned second);

    void SetCarAnimationPositions();
    void SelectNamedCars();
    static void SelectNISCars();
    void CreateCarAnimationControllers();
    void CreateAnimEntities();
    bool BindToGame();
    void BindCars();
    void UnbindCars();
    void ClearCarControllers();
    void PlaceCar(unsigned index, void* controller, unsigned timeWord);
    void ResetCarSlots();
    void ReleaseCarSlots(unsigned timeWord);

    void UpdateTime(unsigned timeWord);
    void UpdateCars(unsigned timeWord);

private:
    friend struct ScenePlaybackEntries;
    friend struct SceneLifecycleEntries;
    friend struct SceneStateEntries;
    friend struct SceneCarEntries;
    friend struct SceneQueryEntries;
    unsigned PauseResult();
    unsigned CopyElapsedTimeArgument(const volatile unsigned& outputWord, unsigned& output) const;
    unsigned GetNameArgument(const volatile unsigned& outputWord);
    void PlaceCarArguments(const volatile unsigned* words);
    void ReleaseCarSlotsArgument(const volatile unsigned& timeWord);
    void SetStateArgument(const volatile unsigned& wanted);
    void SetTimeArgument(const volatile unsigned& timeWord);
    SceneProperty* FindPropertyArgument(void* const volatile& key);
    void* FindOrAddPropertyArgument(void* key, const volatile unsigned& kind);
    void InitializeArguments(const volatile unsigned* words);
    void RenderEffectsArguments(const volatile unsigned& viewWord,
                                const volatile unsigned& flagsWord);
    CAnimScene* DeleteArgument(const volatile unsigned& flags);
    static unsigned CreateArguments(CAnimPlayer& player, const volatile unsigned* words);
    void UpdateTimeArgument(const volatile unsigned& timeWord);
    void UpdateCarsArgument(const volatile unsigned& timeWord);
};

// 0x00450DC0 links +4/+8 then loads the DWORD ticket at +C.
// 0x0044FBB0 initializes the heads at +14/+30 and increments that ticket
// modulo 2^32 before its signed comparison with 0x10000.
static_assert(sizeof(CAnimScene) == 0x120);
static_assert(sizeof(SceneEntityLink) == 0x0c);
static_assert(sizeof(ScenePropertyLink) == 8);
static_assert(sizeof(SceneProperty) == 0x14);
static_assert(offsetof(SceneProperty, link) == 4);
static_assert(offsetof(SceneProperty, key) == 0x0c);
static_assert(offsetof(SceneProperty, value) == 0x10);
static_assert(offsetof(CAnimScene, initialMatrix) == 0x50);
static_assert(offsetof(CAnimScene, offsetMatrix) == 0x90);
static_assert(offsetof(CAnimScene, combinedMatrix) == 0xd0);
static_assert(offsetof(CAnimScene, unknown11c) == 0x11c);
static_assert(offsetof(CAnimScene, field_4) == 0x4);
static_assert(offsetof(CAnimScene, field_8) == 0x8);
static_assert(offsetof(CAnimScene, field_c) == 0xc);
static_assert(offsetof(CAnimScene, field_14) == 0x14);
static_assert(offsetof(CAnimScene, field_34) == 0x34);
static_assert(offsetof(CAnimScene, field_0) == 0x0);
static_assert(offsetof(CAnimScene, field_10) == 0x10);
static_assert(offsetof(CAnimScene, field_18) == 0x18);
static_assert(offsetof(CAnimScene, field_1c) == 0x1c);
static_assert(offsetof(CAnimScene, field_20) == 0x20);
static_assert(offsetof(CAnimScene, field_24) == 0x24);
static_assert(offsetof(CAnimScene, field_28) == 0x28);
static_assert(offsetof(CAnimScene, field_2c) == 0x2c);
static_assert(offsetof(CAnimScene, field_30) == 0x30);
static_assert(offsetof(CAnimScene, field_38) == 0x38);
static_assert(offsetof(CAnimScene, field_3c) == 0x3c);
static_assert(offsetof(CAnimScene, field_40) == 0x40);
static_assert(offsetof(CAnimScene, field_50) == 0x50);
static_assert(offsetof(CAnimScene, field_54) == 0x54);
static_assert(offsetof(CAnimScene, field_58) == 0x58);
static_assert(offsetof(CAnimScene, field_5c) == 0x5c);
static_assert(offsetof(CAnimScene, field_60) == 0x60);
static_assert(offsetof(CAnimScene, field_64) == 0x64);
static_assert(offsetof(CAnimScene, field_68) == 0x68);
static_assert(offsetof(CAnimScene, field_6c) == 0x6c);
static_assert(offsetof(CAnimScene, field_70) == 0x70);
static_assert(offsetof(CAnimScene, field_74) == 0x74);
static_assert(offsetof(CAnimScene, field_78) == 0x78);
static_assert(offsetof(CAnimScene, field_7c) == 0x7c);
static_assert(offsetof(CAnimScene, field_80) == 0x80);
static_assert(offsetof(CAnimScene, field_84) == 0x84);
static_assert(offsetof(CAnimScene, field_88) == 0x88);
static_assert(offsetof(CAnimScene, field_8c) == 0x8c);
static_assert(offsetof(CAnimScene, field_90) == 0x90);
static_assert(offsetof(CAnimScene, field_94) == 0x94);
static_assert(offsetof(CAnimScene, field_98) == 0x98);
static_assert(offsetof(CAnimScene, field_9c) == 0x9c);
static_assert(offsetof(CAnimScene, field_a0) == 0xa0);
static_assert(offsetof(CAnimScene, field_a4) == 0xa4);
static_assert(offsetof(CAnimScene, field_a8) == 0xa8);
static_assert(offsetof(CAnimScene, field_ac) == 0xac);
static_assert(offsetof(CAnimScene, field_b0) == 0xb0);
static_assert(offsetof(CAnimScene, field_b4) == 0xb4);
static_assert(offsetof(CAnimScene, field_b8) == 0xb8);
static_assert(offsetof(CAnimScene, field_bc) == 0xbc);
static_assert(offsetof(CAnimScene, field_c0) == 0xc0);
static_assert(offsetof(CAnimScene, field_c4) == 0xc4);
static_assert(offsetof(CAnimScene, field_c8) == 0xc8);
static_assert(offsetof(CAnimScene, field_cc) == 0xcc);
static_assert(offsetof(CAnimScene, field_d0) == 0xd0);
static_assert(offsetof(CAnimScene, field_d4) == 0xd4);
static_assert(offsetof(CAnimScene, field_d8) == 0xd8);
static_assert(offsetof(CAnimScene, field_dc) == 0xdc);
static_assert(offsetof(CAnimScene, field_e0) == 0xe0);
static_assert(offsetof(CAnimScene, field_e4) == 0xe4);
static_assert(offsetof(CAnimScene, field_e8) == 0xe8);
static_assert(offsetof(CAnimScene, field_ec) == 0xec);
static_assert(offsetof(CAnimScene, field_f0) == 0xf0);
static_assert(offsetof(CAnimScene, field_f4) == 0xf4);
static_assert(offsetof(CAnimScene, field_f8) == 0xf8);
static_assert(offsetof(CAnimScene, field_fc) == 0xfc);
static_assert(offsetof(CAnimScene, field_100) == 0x100);
static_assert(offsetof(CAnimScene, field_104) == 0x104);
static_assert(offsetof(CAnimScene, field_108) == 0x108);
static_assert(offsetof(CAnimScene, field_10c) == 0x10c);
static_assert(offsetof(CAnimScene, field_110) == 0x110);
static_assert(offsetof(CAnimScene, field_114) == 0x114);
static_assert(offsetof(CAnimScene, field_118) == 0x118);

}  // namespace nfs::anim
