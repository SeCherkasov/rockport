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
#include "core/original_data/shared/objects.h"

// EitherGlobalMatches, zWorld.obj.

namespace nfs::sweep19 {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using ThisOnlyRetFn = void* NFS_THISCALL(void*);

}  // namespace

// 0x00744C00. The same test as 0x00744BB0, run against two global list heads
// (0x00919694 and 0x00919704) instead of an owner's. Either one matching
// answers 1.
int NFS_THISCALL EitherGlobalMatches_744c00(void* self) {
    auto* const carrenderconn = static_cast<::nfs::attrib::CarRenderConn*>(self);
    void* held = NFS_OBJ(bss_00919650, .field_44);
    if (held != reinterpret_cast<void*>(NFS_AT(bss_00919650, __builtin_offsetof(::nfs::copy::Bss_00919650, field_44))) && held != nullptr) {
        const unsigned node_address = reinterpret_cast<unsigned>(held) - 4u;
        if (node_address != 0u) {
            void* const node = reinterpret_cast<void*>(node_address);
            void* const* const vtable =
                *reinterpret_cast<void* const* const*>(node);
            void* const record =
                reinterpret_cast<ThisOnlyRetFn*>(vtable[4])(node);
            if (record != nullptr &&
                At<unsigned>(record, 0x94) == carrenderconn->field_30) {
                return 1;
            }
        }
    }
    held = NFS_OBJ(bss_009196C0, .field_44);
    if (held != reinterpret_cast<void*>(NFS_AT(bss_009196C0, __builtin_offsetof(::nfs::copy::Bss_009196C0, field_44))) && held != nullptr) {
        const unsigned node_address = reinterpret_cast<unsigned>(held) - 4u;
        if (node_address != 0u) {
            void* const node = reinterpret_cast<void*>(node_address);
            void* const* const vtable =
                *reinterpret_cast<void* const* const*>(node);
            void* const record =
                reinterpret_cast<ThisOnlyRetFn*>(vtable[4])(node);
            if (record != nullptr &&
                At<unsigned>(record, 0x94) == carrenderconn->field_30) {
                return 1;
            }
        }
    }
    return 0;
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x00744c00, nfs::sweep19::EitherGlobalMatches_744c00);
NFS_DIAGNOSTIC_CODE(0x00744c00, nfs::sweep19::EitherGlobalMatches_744c00);
