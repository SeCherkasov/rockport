#include "game/audio/state/audio_clock_state.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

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

// 0x0082D6C0, 61 bytes. Stamps a record: +0x1C the tag, +0x10 the clock
// at 0x009C2980, +0x14 `value`, +0x18 the halfword from slot +0x2C of
// the device at +0x12C (thiscall, no arguments), +0x1A the level sign-
// extended and byte +0x03 the level. cdecl, `ret`; the caller 0x0082EFB0
// ignores eax.
using Stamp82d6c0Fn = short NFS_THISCALL(void* self);

void Stamp_82d6c0(void* record, signed char level, unsigned value,
                  short tag) {
    At<short>(record, 0x1c) = tag;
    At<unsigned>(record, 0x10) = ::nfs::audio::AudioGroupTimestamp();
    At<unsigned>(record, 0x14) = value;
    void* const device = At<void*>(record, 0x12c);
    At<short>(record, 0x18) = Slot<Stamp82d6c0Fn>(device, 0x2c)(device);
    At<short>(record, 0x1a) = level;
    At<signed char>(record, 0x3) = level;
}
// 0x0082D7D0, 80 bytes. Primes a channel record: +0x54 = third argument,
// +0x50 = the word at 0x009C2980, halfword +0x5C = fourth argument,
// halfword +0x58 = slot +0x4C of the device at +0x12C (thiscall, none),
// halfword +0x5A = the rate clamped to 0x800..0x2000 (signed). cdecl,
// `ret`; eax is left holding the rate as given.
using Rate82d7d0Fn = int NFS_THISCALL(void* self);

int Prime_82d7d0(void* record, int rate, unsigned value,
                 unsigned short tag) {
    const unsigned stamp = ::nfs::audio::AudioGroupTimestamp();
    At<unsigned>(record, 0x54) = value;
    void* const device = At<void*>(record, 0x12c);
    At<unsigned>(record, 0x50) = stamp;
    At<unsigned short>(record, 0x5c) = tag;
    At<unsigned short>(record, 0x58) = static_cast<unsigned short>(
        Slot<Rate82d7d0Fn>(device, 0x4c)(device));
    int clamped = rate;
    if (rate < 0x800) {
        clamped = 0x800;
    }
    if (rate >= 0x2000) {
        clamped = 0x2000;
    }
    At<unsigned short>(record, 0x5a) = static_cast<unsigned short>(clamped);
    return rate;
}
// 0x0082FD90, 97 bytes. Nearest of `count` four-byte entries to `value`:
// the distance of an entry is the smaller of |e[0]-v| and |e[1]-v| over
// signed bytes, the first entry strictly closer than the best so far (seed
// 0x7F, best seeded with the table) wins, and its halfword at +2 is the
// answer. A count not above zero answers -1. Cdecl, `ret`.
int Nearest_82fd90(int count, int value, const unsigned char* entries) {
    if (count <= 0) {
        return -1;
    }
    const unsigned char* best = entries;
    int bestDistance = 0x7f;
    const unsigned char* entry = entries;
    for (int left = count; left != 0; --left) {
        int first = static_cast<signed char>(entry[0]) - value;
        int second = static_cast<signed char>(entry[1]) - value;
        if (first < 0) {
            first = -first;
        }
        if (second < 0) {
            second = -second;
        }
        const int distance = first < second ? first : second;
        if (bestDistance > distance) {
            bestDistance = distance;
            best = entry;
        }
        entry += 4;
    }
    return *reinterpret_cast<const unsigned short*>(best + 2);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082d6c0, nfs::audio::Stamp_82d6c0);
NFS_DIAGNOSTIC_CODE(0x0082d6c0, nfs::audio::Stamp_82d6c0);
NFS_BIND_CODE(0x0082d7d0, nfs::audio::Prime_82d7d0);
NFS_DIAGNOSTIC_CODE(0x0082d7d0, nfs::audio::Prime_82d7d0);
NFS_BIND_CODE(0x0082fd90, nfs::audio::Nearest_82fd90);
NFS_DIAGNOSTIC_CODE(0x0082fd90, nfs::audio::Nearest_82fd90);
