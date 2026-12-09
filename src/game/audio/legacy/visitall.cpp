#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// VisitAll, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using VisitFn_4d9190 = void NFS_THISCALL(void* self);

}  // namespace

// 0x004D9190, 24 bytes, shared by thirteen vtable slots. Calls slot +0x18
// of every node in the list at +0x24 (next at +0x04). Thiscall, `ret`.
void NFS_THISCALL VisitAll_4d9190(void* self) {
    for (void* node = At<void*>(self, 0x24u); node != nullptr;
         node = At<void*>(node, 0x4u)) {
        Slot<VisitFn_4d9190>(node, 0x18u)(node);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004D91B0, 24 bytes. Same walk calling slot +0x28. Thiscall, `ret`.
void NFS_THISCALL VisitAll_4d91b0(void* self) {
    for (void* node = At<void*>(self, 0x24u); node != nullptr;
         node = At<void*>(node, 0x4u)) {
        Slot<VisitFn_4d9190>(node, 0x28u)(node);
    }
}

}  // namespace nfs::audio


NFS_BIND_CODE(0x004d9190, nfs::audio::VisitAll_4d9190);
NFS_DIAGNOSTIC_CODE(0x004d9190, nfs::audio::VisitAll_4d9190);
NFS_BIND_CODE(0x004d91b0, nfs::audio::VisitAll_4d91b0);
NFS_DIAGNOSTIC_CODE(0x004d91b0, nfs::audio::VisitAll_4d91b0);
