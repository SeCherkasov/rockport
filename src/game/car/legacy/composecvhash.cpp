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

// ComposeCvHash, zWorld.obj.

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

// 0x00747FC0. The "_CV" name hash of the record this object indexes: the
// record table is at 0x009B09D8 with a stride of 0xD0 and the name at +0x10.
// If the object carries a list at +0xA4 and the byte at +0x28B is set, the
// list's own "CV" entry overrides the computed hash with its +0x04.
unsigned NFS_THISCALL ComposeCvHash_747fc0(void* self) {
    const unsigned record =
        At<unsigned>(self, 0x0) * 0xd0u + NFS_OBJ(bss_009B09D8);
    if (record == 0u) {
        return 0u;
    }
    const unsigned composed = ::nfs::str::HashSeeded(
        Text(NFS_AT(carVariantHashSuffix)),
        ::nfs::str::Hash(reinterpret_cast<const char*>(record + 0x10)));
    void* const list = At<void*>(self, 0xa4);
    if (list != nullptr && At<unsigned char>(self, 0x28b) != 0) {
        const unsigned key = ::nfs::str::Hash("CV");
        void* const entry = ::nfs::Named<Lookup_739730Fn>(&::nfs::car::Lookup_739730)(
            list, reinterpret_cast<void*>(key), nullptr);
        if (entry != nullptr) {
            return At<unsigned>(entry, 0x4);
        }
    }
    return composed;
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x00747fc0, nfs::sweep19::ComposeCvHash_747fc0);
NFS_DIAGNOSTIC_CODE(0x00747fc0, nfs::sweep19::ComposeCvHash_747fc0);
