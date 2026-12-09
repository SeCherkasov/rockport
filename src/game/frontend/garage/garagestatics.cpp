#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// A static initialiser of the garage (unassigned_29.obj, the image's
// table of dynamic initialisers): the garage state object at 0x009B9EC0
// is built and its teardown registered.

namespace nfs::frontend {


// 0x0088DAC0, 22 bytes. Builds the garage state at 0x009B9EC0 through
// 0x007B57C0 and registers 0x0088F130 (`mov ecx,0x009B9EC0; jmp
// 0x007B5820`, its destructor) with atexit; atexit's answer is the
// answer. Cdecl, bare `ret`.
int Initialise_88dac0() {
    reinterpret_cast<CarCustomizeManager*>(NFS_AT(carCustomizationStorage))->InitializeState();
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(CodeAddress<void (*)()>(0x0088f130u));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0088dac0, nfs::frontend::Initialise_88dac0);
NFS_DIAGNOSTIC_CODE(0x0088dac0, nfs::frontend::Initialise_88dac0);
