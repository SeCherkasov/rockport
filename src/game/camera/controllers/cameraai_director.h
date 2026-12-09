#pragma once

#include <cstddef>

#include "core/original.h"
#include "game/message/queues/actionqueue.h"

namespace nfs::camera {

struct __attribute__((may_alias)) DirectorShotName {
    unsigned low;
    unsigned high;
    unsigned folded;
    const char* text;
};
static_assert(sizeof(DirectorShotName) == 16);

struct CameraDirectorAction;
struct CameraDirectorActionTable {
    void NFS_THISCALL (*dispose)(CameraDirectorAction*, unsigned);
    void NFS_THISCALL (*update)(CameraDirectorAction*, float);
    union {
        void* unk08;
        void NFS_THISCALL (*reset)(CameraDirectorAction*);
    };
    const volatile DirectorShotName* NFS_THISCALL (*name)(CameraDirectorAction*);
    void NFS_THISCALL (*copyName)(CameraDirectorAction*, volatile DirectorShotName*);
    union {
        void* unk14;
        void* NFS_THISCALL (*queryAction)(CameraDirectorAction*);
    };
    void NFS_THISCALL (*carry)(CameraDirectorAction*, unsigned);
};
static_assert(offsetof(CameraDirectorActionTable, reset) == 0x08);
static_assert(offsetof(CameraDirectorActionTable, name) == 0x0c);
static_assert(offsetof(CameraDirectorActionTable, queryAction) == 0x14);
static_assert(offsetof(CameraDirectorActionTable, carry) == 0x18);
struct __attribute__((may_alias)) CameraDirectorAction {
    const CameraDirectorActionTable* volatile callbacks;
    unsigned char interfaces[0x14];

    static CameraDirectorAction* NFS_THISCALL Construct(CameraDirectorAction*);
    static void* NFS_THISCALL DestroyEntry(CameraDirectorAction*)
        __attribute__((naked, noipa));
    static CameraDirectorAction* NFS_THISCALL DeleteEntry(CameraDirectorAction*, unsigned)
        __attribute__((naked, noipa));

private:
    static CameraDirectorAction* DeleteIncoming(
        CameraDirectorAction*, const volatile unsigned char*)
        __attribute__((force_align_arg_pointer, noipa));
};
static_assert(offsetof(CameraDirectorAction, interfaces) == 4);
static_assert(sizeof(CameraDirectorAction) == 0x18);


// Director allocation and owned queue, witnessed by 480D20/480DD0/484060.
// The field_* aliases retain the existing 4797F0 surface's layout contract.
struct __attribute__((may_alias)) CameraAI_Director {
    volatile unsigned vtable;
    unsigned char unk04[4];
    union { volatile int slot; int field_8; };
    unsigned char unk0c[4];
    union { volatile unsigned shotLow; unsigned field_10; };
    union { volatile unsigned shotHigh; unsigned field_14; };
    union { volatile unsigned shotHash; unsigned field_18; };
    union { const char* volatile shotText; unsigned field_1c; };
    union { CameraDirectorAction* volatile action; void* field_20; };
    message::ActionQueue queue;
    volatile unsigned char started;
    unsigned char unk2b1[3];
    union { volatile float blendCountdown; float field_2b4; volatile unsigned blendCountdownBits; };
    union { volatile float shotCountdown; volatile unsigned shotCountdownBits; };
    volatile unsigned char published;
    unsigned char unk2bd[3];
    union { volatile unsigned carriedWord; void* field_2c0; };

    unsigned char unk2c4[4];

    static CameraAI_Director* ConstructArguments(CameraAI_Director*,
                                                 const volatile unsigned& actualOwner);
    void Destroy();
    static CameraAI_Director* DeleteArguments(CameraAI_Director*,
                                              const volatile unsigned& actualFlags);
    static void SynchronizeAndUpdate(const volatile unsigned& actualStep);

    void TotaledStart();
    void SelectAction();
    void SelectShot(volatile DirectorShotName& actualName);
    void Reset();
    void ResetMomentStream();
    static void SendMatching(const volatile int& actualSlot,
                             const char* const volatile& actualText);
    static void ResetAll();
    CameraDirectorAction* Advance(const volatile float& elapsed);
    static CameraDirectorAction* AdvanceFrame(CameraAI_Director*,
                                               const volatile float* elapsed);

private:
    struct SelectionScratch;
    void PrepareSelection(SelectionScratch&);
    void OfferTrackCar(SelectionScratch&);
    void UseIceFallback();
    void NotifyFinished(SelectionScratch&);
    void SettleAction(SelectionScratch&);
    void AdoptShot(const volatile DirectorShotName&);
    volatile DirectorShotName& ShotStorage();

    static void StartTotaledPacket(CameraAI_Director*);
    static void NameShot(CameraAI_Director*, const char*);
    static unsigned char MatchesShot(CameraAI_Director*, const char*);
    static void InitializeTrackToken(CameraAI_Director*, volatile unsigned*);
    static void SendFinished(SelectionScratch*);
    static void PublishAction(CameraAI_Director*, CameraDirectorAction* made,
                              volatile unsigned* frameWord);
};
static_assert(sizeof(CameraAI_Director) == 0x2c8);
static_assert(offsetof(CameraAI_Director, queue) == 0x24);
static_assert(offsetof(CameraAI_Director, started) == 0x2b0);
static_assert(offsetof(CameraAI_Director, slot) == 8);
static_assert(offsetof(CameraAI_Director, shotLow) == 0x10);
static_assert(offsetof(CameraAI_Director, shotHigh) == 0x14);
static_assert(offsetof(CameraAI_Director, shotHash) == 0x18);
static_assert(offsetof(CameraAI_Director, shotText) == 0x1c);
static_assert(offsetof(CameraAI_Director, action) == 0x20);
static_assert(offsetof(CameraAI_Director, blendCountdown) == 0x2b4);
static_assert(offsetof(CameraAI_Director, shotCountdown) == 0x2b8);
static_assert(offsetof(CameraAI_Director, published) == 0x2bc);
static_assert(offsetof(CameraAI_Director, carriedWord) == 0x2c0);

CameraAI_Director* NFS_THISCALL ConstructCameraDirector(CameraAI_Director*, unsigned);
void NFS_THISCALL DestroyCameraDirector(CameraAI_Director*);
CameraAI_Director* NFS_THISCALL DeleteCameraDirector(CameraAI_Director*, unsigned);
void UpdateCameraDirectors(unsigned stepBits);

// The explicit shot front exposes the original by-value sixteen-byte name.
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL SelectCameraDirectorShot(CameraAI_Director*, DirectorShotName);
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void SendCameraDirectorShot(int, const char*);
void NFS_THISCALL ResetCameraDirector(CameraAI_Director*);
void ResetCameraDirectors();
void NFS_THISCALL ResetCameraDirectorMomentStream(CameraAI_Director*);

} // namespace nfs::camera
