#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/packages/package_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void SetNamedValue_571f30(const char* name, unsigned value);
}  // namespace nfs::frontend



// PushScreen, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00597B90, 117 bytes. Pushes a package screen: the factory 0x58E940 is
// registered for the package name (0x571f30), the package of the third
// argument is looked up (0x516af0) and the name queued for a push
// (0x5257f0 with 0, 0, 0), both on [0x91cadc]. With package data
// (0x585820 on [0x91d21c]) its object +0x1C, when set, records the third
// and first arguments (0x56aba0) and is answered; the looked-up package
// goes to 0x91CF44 on both paths, and 0 is answered without data.
// Cdecl, three stack words, bare ret.
void* PushScreen_597b90(unsigned value, const char* name, void* screen) {
    using RegisterFn = void(const char*, unsigned);
    using PushFn = void NFS_THISCALL(void*, const char*, void*, int, int);
    using RecordFn = void NFS_THISCALL(void*, void*, unsigned);
    ::nfs::Named<RegisterFn>(&::nfs::frontend::SetNamedValue_571f30)(name, CodeAddress(0x0058e940u));
    void* const package =
        ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(screen));
    ::nfs::frontend::ScreenPackageStack::PushAs<PushFn>(NFS_OBJ(publishedFrontendController), name, nullptr,
                                0, 0);
    FEPackageData* const data = FEPackageManager::Current()->FindData(name);
    if (data == nullptr) {
        Global<void*>(NFS_AT(bss_0091CF44)) = package;
        return nullptr;
    }
    void* const object = static_cast<volatile FEPackageData*>(data)->handler;
    if (object != nullptr) {
        ::nfs::CodeAt<RecordFn>(0x0056aba0u)(object, screen, value);
    }
    Global<void*>(NFS_AT(bss_0091CF44)) = package;
    return object;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00597b90, nfs::frontend::PushScreen_597b90);
NFS_DIAGNOSTIC_CODE(0x00597b90, nfs::frontend::PushScreen_597b90);
