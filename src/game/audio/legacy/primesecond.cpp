#include "game/audio/state/audio_clock_state.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// PrimeSecond, EA library unit 22.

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

// 0x0082D780, 77 bytes. Primes a channel record's second stage: +0x44 =
// third argument, +0x40 = the word at 0x009C2980, halfword +0x4C = fourth
// argument, halfword +0x48 = slot +0x44 of the device at +0x12C
// (thiscall, none), halfword +0x4A = the rate clamped to 0..0x4000
// (signed). cdecl, `ret`; eax is left holding the rate as given.
using Rate82d780Fn = int NFS_THISCALL(void* self);

int PrimeSecond_82d780(void* record, int rate, unsigned value,
                       unsigned short tag) {
    const unsigned stamp = ::nfs::audio::AudioGroupTimestamp();
    At<unsigned>(record, 0x44) = value;
    void* const device = At<void*>(record, 0x12c);
    At<unsigned>(record, 0x40) = stamp;
    At<unsigned short>(record, 0x4c) = tag;
    At<unsigned short>(record, 0x48) = static_cast<unsigned short>(
        Slot<Rate82d780Fn>(device, 0x44)(device));
    int clamped = rate;
    if (rate < 0) {
        clamped = 0;
    }
    if (rate >= 0x4000) {
        clamped = 0x4000;
    }
    At<unsigned short>(record, 0x4a) = static_cast<unsigned short>(clamped);
    return rate;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082d780, nfs::audio::PrimeSecond_82d780);
NFS_DIAGNOSTIC_CODE(0x0082d780, nfs::audio::PrimeSecond_82d780);
