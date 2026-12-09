#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

// WriteSlotWordsForMask, EA library unit 22.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The base of the table of slots. It is a pointer in `.data`, and the
// original re-reads it at every use rather than holding it; so does the code
// below.
inline unsigned char* SlotTable() {
    return Global<unsigned char*>(::nfs::audio::ActiveBankAddress());
}

}  // namespace

// 0x0082E170. Walks the twenty-four slots four times over and writes two
// words into every slot the caller's mask names. Answers 0 if it touched at
// least one slot, -8 if it touched none, and -18 if the guard at 0x00829410
// refused.
//
// The guard is taken before anything else and released at 0x00829450 on the
// way out -- but only on the way out through the walk. The refusal path
// returns without a release, which is why the release is not written here as
// an exit of the whole body.
//
// The four outer turns exist for the gate at 0x0082E390 alone: it is asked
// once per turn with the same mask, and a turn it refuses skips the whole
// walk. MSVC wrote the walk out six slots at a time; the bit each slot
// answers to steps by one, so slot n answers to bit n -- the same numbering
// 0x0082C880 lays down.
//
// The two words: +0x2A always takes the caller's byte, sign-extended to
// sixteen bits; +0x2C takes the low half of the caller's fourth argument, and
// only when that argument is not negative. The third argument is never read
// by this body at all.
int WriteSlotWordsForMask_82e170(int mask, int level, int /*unused*/,
                                 int value) {
    if (::nfs::audio::AudioGroupRegistry::Acquire() == 0) {
        return -18;
    }

    int answer = -8;

    for (int turn = 0; turn < 4; ++turn) {
        if (AudioGroupRegistry::ActivateBank(turn, mask) == 0) {
            continue;
        }

        unsigned offset = 0x44;
        int bit = 2;
        for (int block = 0; block < 4; ++block) {
            for (int step = 0; step < 6; ++step) {
                void* const slot = *reinterpret_cast<void**>(
                    SlotTable() + offset + step * 4 - 4);
                if (slot == nullptr) {
                    continue;
                }
                if ((mask & (1 << (bit - 2 + step))) == 0) {
                    continue;
                }
                At<short>(slot, 0x2a) =
                    static_cast<short>(static_cast<signed char>(level));
                if (value >= 0) {
                    At<short>(slot, 0x2c) = static_cast<short>(value);
                }
                answer = 0;
            }
            bit += 6;
            offset += 0x18;
        }
    }

    ::nfs::audio::AudioGroupRegistry::Release();
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082e170, nfs::audio::WriteSlotWordsForMask_82e170);
NFS_DIAGNOSTIC_CODE(0x0082e170, nfs::audio::WriteSlotWordsForMask_82e170);
