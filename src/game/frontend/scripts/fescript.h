#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// The 0x34-byte script pool element; native lifecycle witnesses 5B3D60,
// 5BF190, 5BF230, 5C2DC0 and 5C2FC0. Position remains untouched by Initialize.
struct ScriptCopyPacket;
struct FEObject;
struct FEEventArray;
struct FEKeyTrack;

struct __attribute__((may_alias)) FEScript {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    union {
        unsigned field_c;
        int duration;
    };
    union {
        unsigned field_10;
        int position;
    };
    union {
        unsigned field_14;
        unsigned repeatMode;
    };
    union {
        unsigned field_18;
        FEScript* next;
    };
    union {
        unsigned field_1c;
        unsigned trackCount;
    };
    union {
        unsigned field_20;
        void* tracks;
    };
    union {
        unsigned field_24;
        unsigned eventCount;
    };
    void* field_28;
    union {
        unsigned field_2c;
        char* name;
    };
    union {
        unsigned field_30;
        unsigned nameHash;
    };

    FEEventArray& EventStorage();

    static void NFS_THISCALL SetName(FEScript* self, const char* name);
    void SetNameBorrowed(const char* volatile& name);
    static void NFS_THISCALL SetRepeatMode(FEScript* self, unsigned char mode);
    static void NFS_THISCALL SetTrackDuration(FEScript* self, unsigned duration);
    static FEKeyTrack* NFS_THISCALL FindTrackByOutput(FEScript* self, unsigned index);

    static void NFS_THISCALL RescaleKeyTimes(FEScript* self, int duration);
    void RescaleKeyTimesBorrowed(volatile int& duration);

    static unsigned char NFS_THISCALL RetargetTrackVector3(
        FEScript* self, int time, int index, const float* target);

    static void SampleTrack(FEScript* self, unsigned char index, int time,
                            unsigned char* outputs);
    static void SampleTrackToObject(FEScript* self, unsigned char index,
                                    int time, FEObject* target);

    static FEScript* NFS_THISCALL Initialize(FEScript* self);
    static void NFS_THISCALL Destroy(FEScript* self);
    static void NFS_THISCALL SetTrackCount(FEScript* self, unsigned count);
    static FEScript* NFS_THISCALL CopyConstruct(FEScript* self,
                                             FEScript* source, unsigned fieldwise);
    static void NFS_THISCALL Assign(FEScript* self, FEScript* source);
    void SetTrackCountBorrowed(volatile unsigned& count);
    FEScript* CopyConstructBorrowed(ScriptCopyPacket& packet);

private:
    void ReleaseName();
    void CopyName(const char* name);
};
static_assert(offsetof(FEScript, field_0) == 0x0);
static_assert(offsetof(FEScript, field_4) == 0x4);
static_assert(offsetof(FEScript, field_8) == 0x8);
static_assert(offsetof(FEScript, field_c) == 0xc);
static_assert(offsetof(FEScript, duration) == 0xc);
static_assert(offsetof(FEScript, field_10) == 0x10);
static_assert(offsetof(FEScript, position) == 0x10);
static_assert(offsetof(FEScript, field_14) == 0x14);
static_assert(offsetof(FEScript, repeatMode) == 0x14);
static_assert(offsetof(FEScript, field_18) == 0x18);
static_assert(offsetof(FEScript, next) == 0x18);
static_assert(offsetof(FEScript, field_1c) == 0x1c);
static_assert(offsetof(FEScript, field_20) == 0x20);
static_assert(offsetof(FEScript, field_24) == 0x24);
static_assert(offsetof(FEScript, eventCount) == 0x24);
static_assert(offsetof(FEScript, field_28) == 0x28);
static_assert(offsetof(FEScript, field_2c) == 0x2c);
static_assert(offsetof(FEScript, field_30) == 0x30);

static_assert(sizeof(FEScript) == 0x34);

}  // namespace nfs::frontend
