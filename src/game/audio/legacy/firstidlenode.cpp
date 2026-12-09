#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// FirstIdleNode, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x004D95E0. The first node of the chain at +0x10 whose byte at +0x38 is
// down, walking on by +0x04, and nothing when every one of them is up. The
// stack argument the original takes is never read.
void* NFS_THISCALL FirstIdleNode_4d95e0(const void* self, unsigned) {
    void* node = At<void*>(self, 0x10);
    while (node != nullptr) {
        if (At<unsigned char>(node, 0x38) == 0u) {
            return node;
        }
        node = At<void*>(node, 0x4);
    }
    return nullptr;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d95e0, nfs::audio::FirstIdleNode_4d95e0);
NFS_DIAGNOSTIC_CODE(0x004d95e0, nfs::audio::FirstIdleNode_4d95e0);
