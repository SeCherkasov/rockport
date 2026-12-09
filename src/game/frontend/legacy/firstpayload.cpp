#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}  // namespace nfs::stl



// FirstPayload, zFe.obj.

namespace nfs::frontend {
namespace {
unsigned char* Bytes_50d700(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
using NodeFn_5273b0 = void* NFS_THISCALL(void* head, unsigned index);

}  // namespace

// 0x005273B0, 26 bytes. Address of the payload (+0x08) of the first node
// of the ring at +0x0C (0x0045D380 with index 0); with no node the
// original answers 0x0C (`xor eax,eax; mov eax,0xc` at 0x005273C2).
// Thiscall, no stack words, `ret`.
unsigned NFS_THISCALL FirstPayload_5273b0(void* self) {
    void* const node = ::nfs::Named<NodeFn_5273b0>(&::nfs::stl::RingNodeAt_45d380)(
        Bytes_50d700(self, 0xcu), 0u);
    if (node == nullptr) {
        return 0xcu;
    }
    return reinterpret_cast<unsigned>(node) + 8u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005273b0, nfs::frontend::FirstPayload_5273b0);
NFS_DIAGNOSTIC_CODE(0x005273b0, nfs::frontend::FirstPayload_5273b0);
