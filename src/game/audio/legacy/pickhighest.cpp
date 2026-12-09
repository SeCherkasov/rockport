#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"

// PickHighest, zSpeech.obj.

namespace nfs::sweep28 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x007082F0  147 bytes. The entry with the largest score, where the flag
// argument decides whether an entry that reports the exception at slot 0x1a0
// counts. The original asks that virtual twice on the same object, once per
// branch, and this keeps both calls.
void* NFS_THISCALL PickHighest_7082f0(void* self, char accept_flagged) {
    void** entry = At<void**>(self, 0x5c);
    if (entry == nullptr ||
        (At<void**>(self, 0x60) - entry) / 2 == 0) {
        return nullptr;
    }

    void* best = nullptr;
    void** const last = At<void**>(self, 0x60);
    for (; entry != last; entry += 2) {
        void* const item = entry[1];
        if (item == nullptr) {
            continue;
        }

        using ScoreFn = float NFS_THISCALL(void*);
        if (best != nullptr) {
            const float here = At<ScoreFn**>(item, 0x00)[22](item);
            const float have = At<ScoreFn**>(best, 0x00)[22](best);
            if (!(have < here)) {
                continue;
            }
        }

        using FlagFn = int NFS_THISCALL(void*);
        if (At<FlagFn**>(item, 0x00)[104](item) != 0 && accept_flagged != 0) {
            best = item;
            continue;
        }
        if (At<FlagFn**>(item, 0x00)[104](item) != 0) {
            continue;
        }
        best = item;
    }
    return best;
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x007082f0, nfs::sweep28::PickHighest_7082f0);
NFS_DIAGNOSTIC_CODE(0x007082f0, nfs::sweep28::PickHighest_7082f0);
