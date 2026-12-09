#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// The class whose vtable is at 0x008B1F28, a flow built on
// Speech::SpeechFlow (speech_speechflow.h holds +0x04..+0x0C), as its
// methods read it. Offsets are from the body at 0x00700C80; the size is not
// known (no constructor read).
// Fields at 0x10, 0x1C, 0x30 are from the bodies at 0x0071B170, 0x0071ED00,
// 0x0071F410.
struct Class_008B1F28 {
    unsigned char pad_0[0x10];
    int field_10;
    unsigned char pad_14[0x8];
    int field_1c;
    float field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
    int field_30;

    // Native entries: ECX is this borrowed flow, no stack words, no reply.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer))
        Update(Class_008B1F28* flow);
    static void NFS_THISCALL __attribute__((force_align_arg_pointer))
        Pace(Class_008B1F28* flow);
    static void NFS_THISCALL __attribute__((force_align_arg_pointer))
        Watch(Class_008B1F28* flow);

private:
    bool ResolvePacingDeadline(void* ai);
    void DispatchPacingSpeech(void* ai, void* roadblock);
    void PublishPacingRequest();
    void UpdateObservedRoadblock(void* ai, void* roadblock);
    void ObserveListener(void* ai, void* roadblock, void* listener);
    void AnnounceFirstEligibleMember(void* roadblock);
    void CheckObservationMode(void* ai);
};
static_assert(offsetof(Class_008B1F28, field_10) == 0x10);
static_assert(offsetof(Class_008B1F28, field_1c) == 0x1c);
static_assert(offsetof(Class_008B1F28, field_20) == 0x20);
static_assert(offsetof(Class_008B1F28, field_24) == 0x24);
static_assert(offsetof(Class_008B1F28, field_28) == 0x28);
static_assert(offsetof(Class_008B1F28, field_2c) == 0x2c);
static_assert(offsetof(Class_008B1F28, field_30) == 0x30);

}  // namespace nfs::audio
