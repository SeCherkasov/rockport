#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// SimSurface lookups in the surface class.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006E95E0, 28 bytes. SimSurface::Lookup: the collection *key of the
// class held at 0x00988E0C (Attrib::Class::GetCollection, 0x00455960,
// thiscall, ret 4), or the default collection held at 0x00988E14 when there
// is none. Called by 0x0066A890 and 0x00763960. cdecl, `ret`.
using Get6e95e0Fn = void* NFS_THISCALL(void* cls, unsigned key);

void* SurfaceLookup_6e95e0(const unsigned* key) {
    void* const found = ::nfs::CodeAt<Get6e95e0Fn>(0x00455960u)(
        NFS_OBJ(bss_00988E0C, .field_00), *key);
    if (found != nullptr) {
        return found;
    }
    return Global<void*>(NFS_AT(bss_00988E14));
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006e95e0, nfs::attrib::SurfaceLookup_6e95e0);
NFS_DIAGNOSTIC_CODE(0x006e95e0, nfs::attrib::SurfaceLookup_6e95e0);
