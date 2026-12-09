#include "game/attrib/instances/default_value.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"

namespace nfs::attrib {

void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);

}  // namespace nfs::attrib

namespace nfs::shape20 {

// The owner arrives in ecx from our own caller and is handed on the same way:
// the original never writes it, and the lookup takes it as `this`.
template <unsigned Key, auto Fallback>
void* NFS_THISCALL AttribValueOrConst(void* owner) {
    void* const value = ::nfs::attrib::GetValuePtr(owner, Key, 0);
    return value != nullptr ? value : reinterpret_cast<void*>(Fallback.Address());
}

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x0062a500, nfs::shape20::AttribValueOrConst<0x46226745u, NFS_COPY_LOCATION(defaultAttributeValueStorage)>);
NFS_DIAGNOSTIC_CODE(0x0062a500, nfs::shape20::AttribValueOrConst<0x46226745u, NFS_COPY_LOCATION(defaultAttributeValueStorage)>);

}  // namespace
