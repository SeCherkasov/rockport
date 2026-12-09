#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "game/attrib/vehicle/carrenderconn.h"

// FirstEntryMatches, zWorld.obj.

namespace nfs::sweep19 {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
using ThisOnlyRetFn = void* NFS_THISCALL(void*);

}  // namespace

// 0x00744BB0. The head slot at owner+0x44 is a list sentinel: the value it
// holds is the first node's +0x04, so the node itself sits four bytes below.
// Its vtable slot 4 answers a record, and the question is whether that
// record's +0x94 is the one this object holds at +0x30.
bool NFS_THISCALL FirstEntryMatches_744bb0(void* self, void* owner) {
    auto* const carrenderconn = static_cast<::nfs::attrib::CarRenderConn*>(self);
    if (owner == nullptr) {
        return false;
    }
    void* const held = At<void*>(owner, 0x44);
    if (held == static_cast<unsigned char*>(owner) + 0x44) {
        return false;
    }
    if (held == nullptr) {
        return false;
    }
    // `lea ecx,[eax-4]; test ecx,ecx`: the node address is carried as a number
    // so that the null test survives -- a compiler is free to decide that a
    // pointer four bytes below a non-null one cannot itself be null.
    const unsigned node_address = reinterpret_cast<unsigned>(held) - 4u;
    if (node_address == 0u) {
        return false;
    }
    void* const node = reinterpret_cast<void*>(node_address);
    void* const* const vtable = *reinterpret_cast<void* const* const*>(node);
    void* const record = reinterpret_cast<ThisOnlyRetFn*>(vtable[4])(node);
    if (record == nullptr) {
        return false;
    }
    return At<unsigned>(record, 0x94) == carrenderconn->field_30;
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x00744bb0, nfs::sweep19::FirstEntryMatches_744bb0);
NFS_DIAGNOSTIC_CODE(0x00744bb0, nfs::sweep19::FirstEntryMatches_744bb0);
