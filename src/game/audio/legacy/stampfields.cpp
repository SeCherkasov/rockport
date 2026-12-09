#include "game/audio/state/audio_clock_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Two more field stamps of a voice record for the rule interpreter at
// 0x0082EFB0 (audio/lib22helpers2.cpp, opcodes 6 and 5), siblings of
// Stamp_82d6c0 in audio/stamp.cpp; and the queued-bytes count of
// the same record's device.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// Slot +0x3C of the device at +0x12C: thiscall, one word (the frame is
// left with `pop esi; pop ebp` and no `mov esp,ebp`, so the slot pops it).
using Level82d700Fn = short NFS_THISCALL(void* device, int which);

// 0x0082D700, 58 bytes. +0x20 the clock at 0x009C2980, +0x24 `value`,
// +0x2C the tag, +0x28 the halfword from slot +0x3C of the device with 0,
// +0x2A the level sign-extended. Cdecl with a frame, bare `ret`; the caller
// reads no eax.
void Stamp_82d700(void* record, signed char level, unsigned value,
                  short tag) {
    At<unsigned>(record, 0x24) = value;
    void* const device = At<void*>(record, 0x12c);
    At<unsigned>(record, 0x20) = ::nfs::audio::AudioGroupTimestamp();
    At<short>(record, 0x2c) = tag;
    At<short>(record, 0x28) = Slot<Level82d700Fn>(device, 0x3c)(device, 0);
    At<short>(record, 0x2a) = level;
}

// Slot +0x34 of the device: thiscall, no words.
using Level82d740Fn = short NFS_THISCALL(void* device);

// 0x0082D740, 56 bytes. The same one field group higher: +0x30 the clock,
// +0x34 `value`, +0x3C the tag, +0x38 the halfword from slot +0x34, +0x3A
// the level sign-extended. Cdecl with a frame, bare `ret`.
void Stamp_82d740(void* record, signed char level, unsigned value,
                  short tag) {
    At<unsigned>(record, 0x34) = value;
    void* const device = At<void*>(record, 0x12c);
    At<unsigned>(record, 0x30) = ::nfs::audio::AudioGroupTimestamp();
    At<short>(record, 0x3c) = tag;
    At<short>(record, 0x38) = Slot<Level82d740Fn>(device, 0x34)(device);
    At<short>(record, 0x3a) = level;
}

// Slot +0x20 of the device: thiscall, one word -- the bytes queued in the
// buffer of that index, negative past the last one.
using Queued82fd50Fn = int NFS_THISCALL(void* device, int index);

// 0x0082FD50, 58 bytes. The sum of slot +0x20 over indices 0, 1, 2, ...
// up to the first negative answer; the device is re-read from +0x12C for
// every call. Cdecl with a frame, bare `ret`.
int QueuedBytes_82fd50(void* record) {
    int total = 0;
    int index = 0;
    void* device = At<void*>(record, 0x12c);
    for (int queued = Slot<Queued82fd50Fn>(device, 0x20)(device, index);
         queued >= 0;
         queued = Slot<Queued82fd50Fn>(device, 0x20)(device, index)) {
        total += queued;
        ++index;
        device = At<void*>(record, 0x12c);
    }
    return total;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082D700, nfs::audio::Stamp_82d700);
NFS_DIAGNOSTIC_CODE(0x0082D700, nfs::audio::Stamp_82d700);
NFS_BIND_CODE(0x0082D740, nfs::audio::Stamp_82d740);
NFS_DIAGNOSTIC_CODE(0x0082D740, nfs::audio::Stamp_82d740);
NFS_BIND_CODE(0x0082FD50, nfs::audio::QueuedBytes_82fd50);
NFS_DIAGNOSTIC_CODE(0x0082FD50, nfs::audio::QueuedBytes_82fd50);
