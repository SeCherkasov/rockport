#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/field.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

namespace nfs::audio {

namespace {

template <class T>
inline T Read(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline T ReadAt(unsigned address) {
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address),
                     sizeof value);
    return value;
}

}  // namespace

// 0x0082D560. Sets one byte -- the volume-shaped percentage at +0x02 -- on
// every live slot the mask names, and tells the slot's helper about the scaled
// figure. It is the near twin of 0x00829140 next door: same guard pair
// (0x00829410 taken, 0x00829450 given back, and a refusal answers -18 without
// giving anything back), same twenty-four slots at +0x40..+0x9C of the table
// behind the pointer at 0x009C2964, same re-read of that pointer on every turn,
// same -8 answer that becomes 0 the first time a slot is touched, and the same
// four outer rounds through 0x0082E390.
//
// What differs is the payload. The value is a signed byte held into 0..100 --
// the original compares with `jle 0x64` and `jge 0` on `bl` -- and a mask of
// exactly -1 also stores it at 0x0090D1E0, which is where 0x0082C880 next door
// reads the byte it puts in +0x02 of a freshly made slot. That is the one place
// the two ends of this field meet, and it is what says the field is this value.
//
// The helper is spoken to only when the signed word at +0x1A is negative, and
// what it is told is `(slotWeight * value) / 100` where the weight is the
// signed byte at +0x03. The original divides by the reciprocal 0x51EB851F with
// `sar 5` and a sign correction, which is what any compiler emits for a signed
// divide by a hundred; written as the division it is.
//
// The store to +0x02 happens whether or not the helper is spoken to -- the
// original puts it before the branch -- and so does the zeroing of the answer.
int PATH_volume(int mask, int value) {
    if (::nfs::audio::AudioGroupRegistry::Acquire() == 0) {
        return -18;
    }

    signed char level = static_cast<signed char>(value);
    if (level > 100) {
        level = 100;
    } else if (level < 0) {
        level = 0;
    }

    if (mask == -1) {
        *reinterpret_cast<signed char*>(NFS_AT(data_0090D1E0)) = level;
    }

    int answer = -8;

    for (int turn = 0; turn < 4; ++turn) {
        if (AudioGroupRegistry::ActivateBank(turn, mask) == 0) {
            continue;
        }

        for (int slot = 0; slot < 24; ++slot) {
            unsigned char* const table = ReadAt<unsigned char*>(::nfs::audio::ActiveBankAddress());
            unsigned char* const entry =
                Read<unsigned char*>(table, 0x40u + 4u * unsigned(slot));
            if (entry == nullptr) {
                continue;
            }
            if ((static_cast<unsigned>(mask) & (1u << slot)) == 0) {
                continue;
            }

            const bool speak = Read<short>(entry, 0x1a) < 0;
            *reinterpret_cast<signed char*>(entry + 0x02) = level;

            if (speak) {
                void* const helper = Read<void*>(entry, 0x12c);
                const int weight = Read<signed char>(entry, 0x03);
                const int scaled = weight * int(level) / 100;
                const unsigned char* vtable =
                    *reinterpret_cast<unsigned char* const*>(helper);
                void(NFS_THISCALL * slotEntry)(void*, int);
                __builtin_memcpy(&slotEntry, vtable + 0x30, sizeof slotEntry);
                slotEntry(helper, scaled);
            }

            answer = 0;
        }
    }

    ::nfs::audio::AudioGroupRegistry::Release();
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082d560, nfs::audio::PATH_volume);
NFS_DIAGNOSTIC_CODE(0x0082d560, nfs::audio::PATH_volume);
