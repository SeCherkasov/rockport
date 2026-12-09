#include "game/frontend/career/rap_sheet_pursuit_levels.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::pursuit_levels_entries {
RapSheetPursuitLevelsScreen* NFS_THISCALL Initialize(void* self, void* setup) {
    return static_cast<RapSheetPursuitLevelsScreen*>(self)->Initialize(setup);
}
void NFS_THISCALL Destroy(void* self) {
    static_cast<RapSheetPursuitLevelsScreen*>(self)->Destroy();
}
void NFS_THISCALL PublishRows(void* self) {
    static_cast<RapSheetPursuitLevelsScreen*>(self)->PublishRows();
}
void NFS_THISCALL PublishProfile(void* self) {
    static_cast<RapSheetPursuitLevelsScreen*>(self)->PublishProfile();
}
void NFS_THISCALL Notify(void* self, unsigned message, void* payload, unsigned, unsigned) {
    static_cast<RapSheetPursuitLevelsScreen*>(self)->HandleMessage(message, payload);
}
__attribute__((naked, noipa)) RapSheetPursuitLevelsScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&RapSheetPursuitLevelsScreen::Create) : "memory");
}
// A cdecl bridge keeps the incoming thiscall flags word borrowed through Destroy.
RapSheetPursuitLevelsScreen* DeleteBody(RapSheetPursuitLevelsScreen* self,
                                       const volatile unsigned& flags) {
    return self->Delete(flags);
}
__attribute__((naked, noipa)) RapSheetPursuitLevelsScreen* NFS_THISCALL Delete(
    RapSheetPursuitLevelsScreen*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteBody) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL PublishRow(
    RapSheetPursuitLevelsScreen*, unsigned, void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 :: "i"(&RapSheetPursuitLevelsScreen::PublishRowIncoming) : "memory");
}
}
#define LEVELS_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::pursuit_levels_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::pursuit_levels_entries::name)
LEVELS_ENTRY(0x00550dc0, Initialize);
LEVELS_ENTRY(0x00550e40, Destroy);
LEVELS_ENTRY(0x00550e20, Delete);
LEVELS_ENTRY(0x00550e50, Notify);
LEVELS_ENTRY(0x005470e0, PublishRows);
LEVELS_ENTRY(0x0052e5f0, PublishProfile);
LEVELS_ENTRY(0x0052e6c0, PublishRow);
LEVELS_ENTRY(0x00571260, Create);
#undef LEVELS_ENTRY
