#include "game/car/original_data/car_variant_suffixes.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// GetVinylLayerMaskHash, zWorld.obj.

namespace nfs::car {
// Ours already, elsewhere in the project.
void* NFS_THISCALL Lookup_739730(void* self, void* first, void* second);
}  // namespace nfs::car

namespace nfs::sweep19 {
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Lookup_739730Fn = decltype(::nfs::car::Lookup_739730);

// 0x00749460. The mask-texture name for one of the record's lists (the array
// at +0x17C): "<part name>_<texture name>_MASK", hashed. The part name comes
// from the 0xD0-byte record table at 0x009B09D8, the texture name from the
// table at 0x009B09BC indexed by the list entry's +0x04. The buffer is the
// original's own 0x40 bytes of stack.
unsigned GetVinylLayerMaskHash(void* record, unsigned slot) {
    void* const list = At<void*>(record, 0x17c + slot * 4u);
    if (list == nullptr) {
        return 0u;
    }
    const unsigned part =
        At<unsigned>(record, 0x0) * 0xd0u + NFS_OBJ(bss_009B09D8);
    const unsigned key = ::nfs::str::Hash(Text(NFS_AT(rdata_008B4C44)));  // "TEXTURE"
    void* const entry = ::nfs::Named<Lookup_739730Fn>(&::nfs::car::Lookup_739730)(
        list, reinterpret_cast<void*>(key), nullptr);
    if (entry == nullptr) {
        return 0u;
    }
    const unsigned texture =
        NFS_OBJ(bss_009B09BC) + At<unsigned>(entry, 0x4) * 4u;
    if (texture == 0u) {
        return 0u;
    }
    char name[0x40];
    ::nfs::str::Copy(name, reinterpret_cast<const char*>(part + 0x10));
    ::nfs::str::Concat(name, name, "_");
    ::nfs::str::Concat(name, name, reinterpret_cast<const char*>(texture));
    ::nfs::str::Concat(name, name, Text(NFS_AT(carVinylMaskSuffix)));  // "_MASK"
    return ::nfs::str::Hash(name);
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x00749460, nfs::sweep19::GetVinylLayerMaskHash);
NFS_DIAGNOSTIC_CODE(0x00749460, nfs::sweep19::GetVinylLayerMaskHash);
