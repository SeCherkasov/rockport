#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/press_start_screen.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void* self, void* setup);
// The constructor's own cleanup credit runs only the completed base.
// 0x007AE580, 117 bytes. Constructor: the menu-screen base 0x00586290
// (thiscall, `ret 0x4`) takes the record, the class vtable 0x008B72CC goes
// in, +0x2C takes the record's +0x8 and +0x30 is cleared; the package at
// +0x10 then prints string 0x63F6A01C (0x0056BC10, cdecl) into field
// 0xB244CF71 with the record's +0x8 plus one (0x005252D0, cdecl printf).
// Answers this. Thiscall, `ret 0x4`; FuncInfo 0x008E6F64.
using Base7ae580Fn = void* NFS_THISCALL(void* self, void* record);
using Print7ae580Fn = int (void* package, unsigned field,
                           const char* format, ...);

namespace {
struct PressStartConstruction {
    PressStartScreen* const screen;
    void* const record;
    volatile bool basePending = false;
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Operate(void* payload);
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) CompleteBase(void* payload) {
        auto& state = *static_cast<PressStartConstruction*>(payload);
        if (state.basePending) {
            state.basePending = false;
            state.screen->base.Destroy();
        }
    }
};
}  // namespace

PressStartScreen* NFS_THISCALL PressStartScreen::Construct(PressStartScreen* self, void* record) {
    PressStartConstruction state{self, record};
    platform::RunWithRuntimeCleanup(PressStartConstruction::Operate,
        PressStartConstruction::CompleteBase, &state);
    return self;
}
void PressStartConstruction::Operate(void* payload) {
    auto& state = *static_cast<PressStartConstruction*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile PressStartScreen*>(self);
    void* const record = state.record;
    ::nfs::Named<Base7ae580Fn>(&::nfs::frontend::ConstructBaseScreen_586290)(self, record);
    fields->base.table = NFS_AT(rdata_008B72B8, 0x14);
    const unsigned count = *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(record) + 0x8);
    void* const package = const_cast<char*>(fields->base.packageName);
    const unsigned displayCount = count + 1u;
    state.basePending = true;
    fields->field_2c = count;
    fields->field_30 = 0;
    const char* const format =
        ::nfs::frontend::language::LookupText(0x63f6a01cu);
    ::nfs::frontend::FormatPackageText(package, 0xb244cf71u, format,
                                             displayCount);
    state.basePending = false;
}

unsigned PressStartScreen::Destroy() {
    static_cast<volatile PressStartScreen*>(this)->base.table = NFS_AT(rdata_008B72B8, 0x14);
    return base.Destroy();
}
PressStartScreen* PressStartScreen::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}
unsigned NFS_THISCALL PressStartScreen::DestroyStorage(PressStartScreen* self) {
    return self->Destroy();
}
PressStartScreen* NFS_THISCALL PressStartScreen::DeleteStorage(PressStartScreen* self, unsigned flags) {
    return self->Delete(flags);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007ae580, nfs::frontend::PressStartScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x007ae580, nfs::frontend::PressStartScreen::Construct);
NFS_BIND_CODE(0x007a3f10, nfs::frontend::PressStartScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x007a3f10, nfs::frontend::PressStartScreen::DestroyStorage);
NFS_BIND_CODE(0x007ae600, nfs::frontend::PressStartScreen::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x007ae600, nfs::frontend::PressStartScreen::DeleteStorage);
