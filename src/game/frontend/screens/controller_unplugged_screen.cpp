#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/controller_unplugged_screen.h"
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
// 0x005493A0, 114 bytes. Constructor: base screen 0x00586290 (thiscall,
// `ret 0x4`) with the argument, vtable 0x0089B220, the argument's +0x8
// kept at +0x2C, and that number plus one printed into the package at
// +0x10 under 0xB244CF71 (FEPrintf 0x005252D0, cdecl, four words) with
// the label 0x54EEFEC2 (0x0056BC10, cdecl). FuncInfo 0x008D206C, no try
// blocks. Thiscall, `ret 0x4`, eax = this.
using Ctor5493a0BaseFn = void* NFS_THISCALL(void* self, void* argument);
using Ctor5493a0PrintFn = int (void* package, unsigned key, unsigned label,
                               unsigned value);

namespace {
struct ControllerUnpluggedConstruction {
    ControllerUnpluggedScreen* const screen;
    void* const argument;
    volatile bool basePending = false;
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Operate(void* payload);
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) CompleteBase(void* payload) {
        auto& state = *static_cast<ControllerUnpluggedConstruction*>(payload);
        if (state.basePending) {
            state.basePending = false;
            state.screen->base.Destroy();
        }
    }
};
}  // namespace

ControllerUnpluggedScreen* NFS_THISCALL ControllerUnpluggedScreen::Construct(ControllerUnpluggedScreen* self, void* argument) {
    ControllerUnpluggedConstruction state{self, argument};
    platform::RunWithRuntimeCleanup(ControllerUnpluggedConstruction::Operate,
        ControllerUnpluggedConstruction::CompleteBase, &state);
    return self;
}
void ControllerUnpluggedConstruction::Operate(void* payload) {
    auto& state = *static_cast<ControllerUnpluggedConstruction*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile ControllerUnpluggedScreen*>(self);
    void* const argument = state.argument;
    ::nfs::Named<Ctor5493a0BaseFn>(&::nfs::frontend::ConstructBaseScreen_586290)(self, argument);
    fields->base.table = NFS_AT(rdata_0089B208, 0x18);
    const unsigned number = *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(argument) + 0x8);
    void* const package = const_cast<char*>(fields->base.packageName);
    *reinterpret_cast<volatile unsigned*>(&fields->field_2c) = number;
    const unsigned displayNumber = number + 1u;
    state.basePending = true;
    const unsigned label = ::nfs::frontend::FindOrFallback(0x54eefec2u);
    ::nfs::frontend::FormatPackageText(package, 0xb244cf71u, reinterpret_cast<const char*>(label),
                                           displayNumber);
    state.basePending = false;
}

unsigned ControllerUnpluggedScreen::Destroy() {
    static_cast<volatile ControllerUnpluggedScreen*>(this)->base.table = NFS_AT(rdata_0089B208, 0x18);
    return base.Destroy();
}
ControllerUnpluggedScreen* ControllerUnpluggedScreen::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}
unsigned NFS_THISCALL ControllerUnpluggedScreen::DestroyStorage(ControllerUnpluggedScreen* self) {
    return self->Destroy();
}
ControllerUnpluggedScreen* NFS_THISCALL ControllerUnpluggedScreen::DeleteStorage(
        ControllerUnpluggedScreen* self, unsigned flags) {
    return self->Delete(flags);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005493a0, nfs::frontend::ControllerUnpluggedScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x005493a0, nfs::frontend::ControllerUnpluggedScreen::Construct);
NFS_BIND_CODE(0x00512260, nfs::frontend::ControllerUnpluggedScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x00512260, nfs::frontend::ControllerUnpluggedScreen::DestroyStorage);
NFS_BIND_CODE(0x005201a0, nfs::frontend::ControllerUnpluggedScreen::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x005201a0, nfs::frontend::ControllerUnpluggedScreen::DeleteStorage);
