#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape5 {

// The node in the slot, or the object's own first word when the slot names the
// object itself, stepped back to the record in front of it.
inline void* NFS_THISCALL NodeBeforeUnless(void* self, void** slot) {
    void* node = *slot;
    if (node == self) {
        node = *reinterpret_cast<void**>(self);
    }
    if (node == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(node) - 4;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x007a7c10, nfs::shape5::NodeBeforeUnless);
NFS_DIAGNOSTIC_CODE(0x007a7c10, nfs::shape5::NodeBeforeUnless);

}  // namespace
