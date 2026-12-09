#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL GetRoadblock_704e00(void* self);
}  // namespace nfs::audio



// FindAccepted, zSpeech.obj.

namespace nfs::sweep28 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

void* NFS_THISCALL Current_704e00(void* self) {
    return ::nfs::Named<void* NFS_THISCALL(void*)>(&::nfs::audio::GetRoadblock_704e00)(self);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00708270  122 bytes. The first entry of the list that answers yes to two
// virtuals and is then accepted by whatever is current. Null when there is
// none, and null at once when nothing is current at all.
void* NFS_THISCALL FindAccepted_708270(void* self) {
    void* const current = Current_704e00(self);
    if (current == nullptr) {
        return nullptr;
    }

    void** entry = At<void**>(self, 0x5c);
    void** const last = At<void**>(self, 0x60);
    for (; entry != last; entry += 2) {
        void* const item = entry[1];

        using AskFn = int NFS_THISCALL(void*);
        if (At<AskFn**>(item, 0x00)[24](item) == 0) {
            continue;
        }
        if (At<AskFn**>(item, 0x00)[103](item) != 0) {
            continue;
        }

        using KeyFn = void* NFS_THISCALL(void*);
        void* const key = At<KeyFn**>(item, 0x00)[10](item);
        using AcceptFn = int NFS_THISCALL(void*, void*);
        if (At<AcceptFn**>(current, 0x00)[22](current, key) != 0) {
            return item;
        }
    }
    return nullptr;
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00708270, nfs::sweep28::FindAccepted_708270);
NFS_DIAGNOSTIC_CODE(0x00708270, nfs::sweep28::FindAccepted_708270);
