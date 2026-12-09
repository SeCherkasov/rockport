#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/legacy/rideinfo.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The static RideInfo at 0x009BA088 (read by frontend/carviewer.cpp,
// frontend/garagerecord.cpp and frontend/lib04helpers.cpp) and the
// teardown of the object 0x009B9EC0 (read by frontend/findorinsert.cpp,
// frontend/catalogueparts.cpp, frontend/kindentries.cpp).

namespace nfs::frontend {
namespace {

// 0x00739A70 -- RideInfo::Init, object in ecx, four stack words,
// `ret 0x10`.
// 0x007B5820 -- the object's destructor, object in ecx, no stack words.

}  // namespace

// 0x0088DAA0, 19 bytes. RideInfo::Init(0x009BA088, -1, 0, 0, 0). Cdecl,
// bare `ret`.
void Initialise_88daa0() {
    RideInfo::Initialize(
        reinterpret_cast<RideInfo*>(NFS_AT(bss_009BA088)), 0xffffffffu, 0, 0, 0);
}

// 0x0088F130, 10 bytes. Teardown: `mov ecx,0x009B9EC0; jmp 0x007B5820`,
// no declared result. Cdecl, no stack words.
void Destroy_88f130() {
    reinterpret_cast<CarCustomizeManager*>(NFS_AT(carCustomizationStorage))->DestroyState();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0088daa0, nfs::frontend::Initialise_88daa0);
NFS_DIAGNOSTIC_CODE(0x0088daa0, nfs::frontend::Initialise_88daa0);
NFS_BIND_CODE(0x0088f130, nfs::frontend::Destroy_88f130);
NFS_DIAGNOSTIC_CODE(0x0088f130, nfs::frontend::Destroy_88f130);
