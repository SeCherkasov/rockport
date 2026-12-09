#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/cstate_base.h"

// FindTagged, zEAXSound2.obj.

namespace nfs::leaf18 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// --------------------------------------------------------------- 0x004D92A0

// A walk over the chain at +0x24, linked through +0x04, for the node whose
// word at +0x20 carries the key in bits 4..10.
//
// The shift is arithmetic and the mask is seven bits: `sar edx,0x4` and then
// `and edx,0x7f`, in that order. The `this` register is overwritten by the
// argument before the loop starts, which costs nothing here because the head
// has already been read out of it.
void* NFS_THISCALL FindTagged_4d92a0(void* self, int key) {
    auto* const base = static_cast<::nfs::audio::CSTATE_Base*>(self);
    void* node = base->field_24;
    while (node != nullptr) {
        if (((At<int>(node, 0x20) >> 4) & 0x7f) == key) {
            return node;
        }
        node = At<void*>(node, 0x4);
    }
    return nullptr;
}

}  // namespace nfs::leaf18

NFS_BIND_CODE(0x004d92a0, nfs::leaf18::FindTagged_4d92a0);
NFS_DIAGNOSTIC_CODE(0x004d92a0, nfs::leaf18::FindTagged_4d92a0);
