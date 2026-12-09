#include "core/fill.h"
#include "core/hook.h"
#include "game/audio/banks/aems_manager.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// NoOneHolds, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}


}  // namespace

// 0x004F2D00. Whether nothing on the ring at 0x0091232C holds the record it is
// handed. The record arrives in ecx and is the only argument the body has.
bool NFS_THISCALL NoOneHolds(void* record) {
    PendingLoadNode* const head =
        static_cast<volatile AemsManager*>(AemsManager::Global())->pending.head;
    PendingLoadNode* node = head->next;
    while (node != head) {
        void* const held = node->value.asset;
        if (held != nullptr && At<void*>(held, 0x14) == record) {
            return false;
        }
        node = node->next;
    }
    return true;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f2d00, nfs::audio::NoOneHolds);
NFS_DIAGNOSTIC_CODE(0x004f2d00, nfs::audio::NoOneHolds);
