#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
void* Make_681410(const char* name, unsigned key);
}  // namespace nfs::car



// IPlaceableScenery, zPhysics.obj.

namespace nfs::car {
// 0x006816A0, 31 bytes. The instance made by 0x00681410 (cdecl, the two
// words in order) is answered as its interface at +0xE4, or null. The
// caller 0x0043DD30 uses eax. cdecl, `ret`.
using Create6816a0MakeFn = void*(const char* name, unsigned key);

void* Create_6816a0(const char* name, unsigned key) {
    unsigned char* const made = static_cast<unsigned char*>(
        ::nfs::Named<Create6816a0MakeFn>(&::nfs::car::Make_681410)(name, key));
    if (made == nullptr) {
        return nullptr;
    }
    return made + 0xe4;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006816a0, nfs::car::Create_6816a0);
NFS_DIAGNOSTIC_CODE(0x006816a0, nfs::car::Create_6816a0);
