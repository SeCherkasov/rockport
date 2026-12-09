#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"

// NotifyOthers, zSpeech.obj.

namespace nfs::sweep28 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00708470  137 bytes. When the argument reports state 1 and there is more
// than one entry, every other entry that reports the exception is told about
// it -- every one, that is, whose identifier differs from the argument's.
void NFS_THISCALL NotifyOthers_708470(void* self, void* source) {
    using AskFn = int NFS_THISCALL(void*);
    if (At<AskFn**>(source, 0x00)[107](source) != 1) {
        return;
    }

    void** const first = At<void**>(self, 0x5c);
    if (first == nullptr) {
        return;
    }
    if (static_cast<unsigned>(At<void**>(self, 0x60) - first) / 2 <= 1) {
        return;
    }
    if (At<int>(self, 0x1d4) == 2) {
        return;
    }

    void** entry = first;
    void** const last = At<void**>(self, 0x60);
    for (; entry != last; entry += 2) {
        void* const item = entry[1];
        if (At<AskFn**>(item, 0x00)[103](item) == 0) {
            continue;
        }

        using IdFn = unsigned NFS_THISCALL(void*);
        void* const other = entry[1];
        const unsigned mine = At<IdFn**>(source, 0x00)[12](source);
        if (At<IdFn**>(other, 0x00)[12](other) == mine) {
            continue;
        }

        void* const target = entry[1];
        using TellFn = void NFS_THISCALL(void*);
        At<TellFn**>(target, 0x00)[73](target);
    }
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00708470, nfs::sweep28::NotifyOthers_708470);
NFS_DIAGNOSTIC_CODE(0x00708470, nfs::sweep28::NotifyOthers_708470);
