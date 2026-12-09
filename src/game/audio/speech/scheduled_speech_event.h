#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
// Observed 0x40-byte event header; payload storage starts immediately after it.
// The descriptor and owner are borrowed. Queue insertion owns no new handle.
struct __attribute__((may_alias)) ScheduledSpeechEvent {
    unsigned descriptor;
    unsigned tag;
    unsigned id;
    void* owner;
    unsigned tick;
    unsigned unk_14;
    unsigned unk_18;
    void* speakerClaims[7];
    unsigned char unk_38;
    unsigned char unk_39;
    unsigned char unk_3a;
    unsigned char priority;
    unsigned short serial;
    unsigned short flags;

    // Raw storage is borrowed; initialization neither allocates nor calls out.
    static ScheduledSpeechEvent* NFS_THISCALL Initialize(void* storage)
        __attribute__((noipa, force_align_arg_pointer));
    // Drops speaker claims and matching registrations; does not free storage.
    // Retains the complete physical EAX result on every native exit.
    static unsigned NFS_THISCALL ReleaseAndUnregister(void* storage)
        __attribute__((noipa, force_align_arg_pointer));

    // Exact deleting publication: ECX storage, actual stack flags, RET4.
    static ScheduledSpeechEvent* NFS_THISCALL ReleaseAndMaybeFreeEntry(
        ScheduledSpeechEvent*, unsigned) __attribute__((naked, noipa));

    static ScheduledSpeechEvent* Schedule(unsigned bytes, const void* payload,
        unsigned descriptor, unsigned tag, void* owner)
        __attribute__((noipa, force_align_arg_pointer));
    static void ScheduleDDay(unsigned char payload);
    static void ScheduleDispIntroRace(unsigned char payload);

    // Cdecl five-word entry; the legacy sixth outgoing word is not an input.
    static ScheduledSpeechEvent* ScheduleEntry(unsigned, const void*, unsigned,
        unsigned, void*) __attribute__((naked, noipa));

private:
    static ScheduledSpeechEvent* ReleaseAndMaybeFree(
        ScheduledSpeechEvent*, volatile unsigned&)
        __attribute__((noipa, force_align_arg_pointer));
    struct Arguments;
    static void ScheduleProtected(void*)
        __attribute__((noipa, force_align_arg_pointer));
    static ScheduledSpeechEvent* ScheduleIncoming(volatile Arguments&)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(sizeof(ScheduledSpeechEvent) == 0x40);
static_assert(offsetof(ScheduledSpeechEvent, owner) == 0xc);
static_assert(offsetof(ScheduledSpeechEvent, tick) == 0x10);
static_assert(offsetof(ScheduledSpeechEvent, speakerClaims) == 0x1c);
static_assert(offsetof(ScheduledSpeechEvent, unk_38) == 0x38);
static_assert(offsetof(ScheduledSpeechEvent, unk_39) == 0x39);
static_assert(offsetof(ScheduledSpeechEvent, unk_3a) == 0x3a);
static_assert(offsetof(ScheduledSpeechEvent, serial) == 0x3c);
static_assert(offsetof(ScheduledSpeechEvent, priority) == 0x3b);
static_assert(offsetof(ScheduledSpeechEvent, flags) == 0x3e);
}  // namespace nfs::audio
