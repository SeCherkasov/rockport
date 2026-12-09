#pragma once
#include "game/audio/vehicle/skid_sound_computation.h"
#if defined(__x86_64__)
namespace nfs::audio {
struct SkidSound : SkidSoundRuntime { void Update(); void Publish(); };
}
#else

#include <cstddef>

#include "core/original.h"

namespace nfs::audio {
// CARSFX_Skids, table899494, factory4F7CF0/48h bytes.
struct __attribute__((may_alias)) SkidSound {
    unsigned table;
    unsigned unk_04;
    unsigned char enabled;
    unsigned char unk_09[3];
    SkidOutputs* outputs;
    void* levels;
    void* source;
    void* settings;
    unsigned short voiceToken;
    unsigned char unk_1E[6];
    int selectionIndex;
    SkidRecord* record;
    int mode;
    unsigned unk_30;
    unsigned unk_34;
    void* controller;
    void* wheel0;
    void* wheel1;
    unsigned unk_44;

    struct AttachmentTail { void* receiver; unsigned target; };
    SkidSound* Construct();
    static SkidSound* Create(unsigned allocationEnd);
    void Destroy();
    SkidSound* Delete(const volatile unsigned& flagsCell);
    void Reset();
    void Stop();
    void Play();
    void Update();
    void Publish();
    static void* NFS_THISCALL PostSurfaceAttribute(SkidSound* sound);
    void Attach(volatile unsigned& controllerCell, AttachmentTail& tail);
    static unsigned TypeInfo();
    static unsigned TypeName();
    static unsigned KindAt(unsigned index);

private:
    static void ReleaseRecord(SkidRecord* held);
    void AttachWheel(void* supplied, unsigned offset, unsigned wheel,
                     volatile unsigned& controllerCell, AttachmentTail& tail);
};
static_assert(sizeof(SkidRecord) == 0x5c);
static_assert(offsetof(SkidRecord, parameters) == 4);
static_assert(sizeof(SkidOutputs) == 0x10);
static_assert(sizeof(SkidSound) == 0x48);
static_assert(sizeof(SkidSound::AttachmentTail) == 8);
#define SKID_OFFSET(member, offset) static_assert(offsetof(SkidSound, member) == offset)
SKID_OFFSET(table, 0);
SKID_OFFSET(enabled, 8);
SKID_OFFSET(outputs, 0xc);
SKID_OFFSET(levels, 0x10);
SKID_OFFSET(source, 0x14);
SKID_OFFSET(settings, 0x18);
SKID_OFFSET(voiceToken, 0x1c);
SKID_OFFSET(selectionIndex, 0x24);
SKID_OFFSET(record, 0x28);
SKID_OFFSET(mode, 0x2c);
SKID_OFFSET(unk_30, 0x30);
SKID_OFFSET(unk_34, 0x34);
SKID_OFFSET(controller, 0x38);
SKID_OFFSET(wheel0, 0x3c);
SKID_OFFSET(wheel1, 0x40);
SKID_OFFSET(unk_44, 0x44);
#undef SKID_OFFSET
}  // namespace nfs::audio

#endif
