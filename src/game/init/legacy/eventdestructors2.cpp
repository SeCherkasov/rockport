#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/init/legacy/class_008a7250.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// One more destructor of the zMain.obj event family: pops the front end's
// package stack and falls back to the base vtable 0x008A66F8. Belongs next
// to init/eventdestructors.cpp.

namespace nfs::init {
namespace {


template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005258B0 -- the front end's package pop, thiscall, `ret 0x4`.
using PackagePopFn = void NFS_THISCALL(void* fe, int count);

}  // namespace

// 0x00624300, 78 bytes. Vtable 0x008A7250 goes in, the front end at
// 0x0091CADC pops with 0, the base vtable goes back. The EH frame only
// unwinds. Thiscall, no stack words, bare `ret`.
void NFS_THISCALL Destroy_624300(void* self) {
    auto* const obj = static_cast<Class_008A7250*>(self);
    obj->field_0 = NFS_AT(rdata_008A7244, __builtin_offsetof(::nfs::copy::Rdata_008A7244, field_0C));
    ::nfs::frontend::ScreenPackageStack::PopAs<PackagePopFn>(NFS_OBJ(publishedFrontendController), 0);
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00624300, nfs::init::Destroy_624300);
NFS_DIAGNOSTIC_CODE(0x00624300, nfs::init::Destroy_624300);
