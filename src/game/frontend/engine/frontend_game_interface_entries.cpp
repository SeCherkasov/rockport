#include "game/frontend/engine/frontend_game_interface.h"
#include "core/hook.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

__attribute__((naked, noipa))
FrontendGameInterface* NFS_THISCALL DeleteFrontendGameInterface(FrontendGameInterface*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_0089B438), &memory::runtime::ReleaseUnspecified);
}

// All three fronts preserve the ORIGINAL S4 cell and hold the incoming ECX
// outside the private aligned frame. Only PackageWasLoaded writes that cell.
#define GAME_INTERFACE_FRONT(Method, Body, Parameter) \
    unsigned NFS_THISCALL FrontendGameInterface::Method( \
        FrontendGameInterface*, Parameter) { \
        asm volatile( \
            "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "leal 8(%%esp), %%eax\n\t" \
            "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "call %P0\n\t" \
            "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
            "ret $4\n\t" : : "i"(&FrontendGameInterface::Body)); \
    }
GAME_INTERFACE_FRONT(PackageWasLoaded, PackageLoadedFromCells, FEPackage*)
GAME_INTERFACE_FRONT(UpdateRecord, UpdateRecordFromCells, FEObject*)
GAME_INTERFACE_FRONT(AdmitMessage, AdmitMessageFromCells, void*)
#undef GAME_INTERFACE_FRONT

void NFS_THISCALL FrontendGameInterface::CompleteMessage(
    FrontendGameInterface*, unsigned) {
    // Native slot 9 changes ECX, then discards the original word. It leaves EAX intact.
    asm volatile("movl %0, %%ecx\n\tret $4"
        : : "m"(*reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CFA8))));
}

// The base callbacks at table +0x48 and +0x4c reject the three-word request.
__attribute__((naked, noipa)) bool NFS_THISCALL DoesPointTouchObject(FrontendGameInterface*, unsigned, unsigned, unsigned) {
    asm volatile("xorb %%al, %%al\n\tret $12" ::: "eax", "cc");
}

__attribute__((naked, noipa)) bool NFS_THISCALL SetCellData(FrontendGameInterface*, unsigned, unsigned, unsigned) {
    asm volatile("xorb %%al, %%al\n\tret $12" ::: "eax", "cc");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005254e0, nfs::frontend::FrontendGameInterface::Initialize);
NFS_DIAGNOSTIC_CODE(0x005254e0, nfs::frontend::FrontendGameInterface::Initialize);
NFS_BIND_CODE(0x00525520, nfs::frontend::FrontendGameInterface::PackageWasLoaded);
NFS_DIAGNOSTIC_CODE(0x00525520, nfs::frontend::FrontendGameInterface::PackageWasLoaded);
NFS_BIND_CODE(0x00516630, nfs::frontend::FrontendGameInterface::UpdateRecord);
NFS_DIAGNOSTIC_CODE(0x00516630, nfs::frontend::FrontendGameInterface::UpdateRecord);
NFS_BIND_CODE(0x005166a0, nfs::frontend::FrontendGameInterface::AdmitMessage);
NFS_DIAGNOSTIC_CODE(0x005166a0, nfs::frontend::FrontendGameInterface::AdmitMessage);
NFS_BIND_CODE(0x00516710, nfs::frontend::FrontendGameInterface::CompleteMessage);
NFS_DIAGNOSTIC_CODE(0x00516710, nfs::frontend::FrontendGameInterface::CompleteMessage);
NFS_BIND_CODE(0x00525500, nfs::frontend::DeleteFrontendGameInterface);
NFS_DIAGNOSTIC_CODE(0x00525500, nfs::frontend::DeleteFrontendGameInterface);

NFS_BIND_CODE(0x005163d0, nfs::frontend::DoesPointTouchObject);
NFS_DIAGNOSTIC_CODE(0x005163d0, nfs::frontend::DoesPointTouchObject);

NFS_BIND_CODE(0x005163e0, nfs::frontend::SetCellData);
NFS_DIAGNOSTIC_CODE(0x005163e0, nfs::frontend::SetCellData);
