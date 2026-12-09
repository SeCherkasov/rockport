#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/career_end_screens.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
volatile unsigned& EndScreenStep() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091CA54));
}
}  // namespace

void CareerEndScreens::Reset() { EndScreenStep() = 0u; }

unsigned CareerEndScreens::CurrentStep() {
    return EndScreenStep();
}

}  // namespace nfs::frontend

// NextEndScreen, zFe.obj.

namespace nfs::sweep18 {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using PushScreenFn = void NFS_THISCALL(void*, const char*, int, int, int);

}  // namespace

// ---------------------------------------------------------------------
// The rest
// ---------------------------------------------------------------------

// 0x00532DD0. Free function, no arguments: step the counter at 0x0091CA54 and
// push the screen its previous value names. Anything past four falls through
// without pushing.
void NextEndScreen_532dd0() {
    const unsigned step = NFS_OBJ(bss_0091CA54)++;
    unsigned name;
    switch (step) {
        case 0: name = NFS_AT(rdata_0089DAE0); break;
        case 1: name = NFS_AT(rdata_0089DAC4); break;
        case 2: name = NFS_AT(rdata_0089DAA8); break;
        case 3: name = NFS_AT(rdata_0089DA8C); break;
        case 4: name = NFS_AT(rdata_0089D1F0); break;
        default: return;
    }
    ::nfs::frontend::ScreenPackageStack::SwitchAs<PushScreenFn>(NFS_OBJ(publishedFrontendController),
                                         reinterpret_cast<const char*>(name),
                                         0, 0, 0);
}

}  // namespace nfs::sweep18

NFS_BIND_CODE(0x00532dd0, nfs::sweep18::NextEndScreen_532dd0);
NFS_DIAGNOSTIC_CODE(0x00532dd0, nfs::sweep18::NextEndScreen_532dd0);

NFS_BIND_CODE(0x00511fe0, nfs::frontend::CareerEndScreens::Reset);
NFS_DIAGNOSTIC_CODE(0x00511fe0, nfs::frontend::CareerEndScreens::Reset);
