#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"



// PackageName, EA library unit 02.

namespace nfs::frontend {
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

// 0x007A1E70, 84 bytes. The name of the front-end package for the current
// state (0x00516E20 on FEManager 0x00516E10): states 2..5 go through the
// jump table 0x007A1EC4 to 0x008B722C, 0x008B7218, 0x008A0D48 and
// 0x008B7210; any other state picks 0x008B7200 when bit 8 of
// [[0x0091CF90]+0x12C] is set, else 0x008B71F8. cdecl, `ret`.
using Name7a1e70ManagerFn = void*();
using Name7a1e70StateFn = unsigned NFS_THISCALL (void* self);

const char* PackageName_7a1e70() {
    FEManager* const manager = FEManager::Current();
    switch (manager->GarageType()) {
    case 2:
        return reinterpret_cast<const char*>(NFS_AT(rdata_008B722C));
    case 3:
        return reinterpret_cast<const char*>(NFS_AT(rdata_008B7218));
    case 4:
        return reinterpret_cast<const char*>(NFS_AT(rdata_008A0D48));
    case 5:
        return reinterpret_cast<const char*>(NFS_AT(rdata_008B7210));
    default:
        break;
    }
    const unsigned flags = At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c);
    return reinterpret_cast<const char*>(((flags >> 8) & 1u) != 0
                                             ? NFS_AT(rdata_008B7200)
                                             : NFS_AT(rdata_008B71F7, 0x1));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a1e70, nfs::frontend::PackageName_7a1e70);
NFS_DIAGNOSTIC_CODE(0x007a1e70, nfs::frontend::PackageName_7a1e70);
