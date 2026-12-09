#include "game/frontend/resources/hud_resource_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::hud_resource_entries {
unsigned __attribute__((noipa, force_align_arg_pointer)) BeginBody(HudResourceManager* self, volatile unsigned* incoming) { return self->BeginArguments(incoming); }
unsigned NFS_THISCALL __attribute__((naked, noipa)) Begin(HudResourceManager*, int, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&BeginBody) : "eax", "memory");
}
void NFS_THISCALL Unload(HudResourceManager* self, unsigned) { self->Unload(); }
void NFS_THISCALL Advance(HudResourceManager* self) { self->AdvanceLoad(); }
const char* Layout(unsigned mode) { return HudResourceManager::LayoutFile(mode); }
unsigned long long __attribute__((noipa, force_align_arg_pointer)) ModeBody(HudResourceManager* self, unsigned originalEax, volatile unsigned* incoming) {
    return self->QueryModeArguments(originalEax, incoming);
}
}
namespace nfs::frontend {
// Existing typed HUD consumers observe AL; the native boundary retains EAX/ECX
// and leaves EDX untouched. An unready manager never reads the incoming cell.
bool NFS_THISCALL __attribute__((naked, noipa)) ModeIs_569530(void*, int) {
    asm volatile("pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t"
                 "leal 8(%%esp), %%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\tmovl %%edx, %%ecx\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "popl %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret $4"
                 : : "i"(&hud_resource_entries::ModeBody) : "eax", "ecx", "memory");
}
}
NFS_BIND_CODE(0x005a6540, nfs::frontend::hud_resource_entries::Begin);
NFS_DIAGNOSTIC_CODE(0x005a6540, nfs::frontend::hud_resource_entries::Begin);
NFS_BIND_CODE(0x0057c530, nfs::frontend::hud_resource_entries::Unload);
NFS_DIAGNOSTIC_CODE(0x0057c530, nfs::frontend::hud_resource_entries::Unload);
NFS_BIND_CODE(0x005694e0, nfs::frontend::hud_resource_entries::Layout);
NFS_DIAGNOSTIC_CODE(0x005694e0, nfs::frontend::hud_resource_entries::Layout);
NFS_BIND_CODE(0x00569530, nfs::frontend::ModeIs_569530);
NFS_DIAGNOSTIC_CODE(0x00569530, nfs::frontend::ModeIs_569530);
NFS_BIND_CODE(0x005a0710, nfs::frontend::hud_resource_entries::Advance);
NFS_DIAGNOSTIC_CODE(0x005a0710, nfs::frontend::hud_resource_entries::Advance);
NFS_BIND_CODE(0x00567120, nfs::frontend::HudResourceManager::CompleteEntryLoad);
NFS_DIAGNOSTIC_CODE(0x00567120, nfs::frontend::HudResourceManager::CompleteEntryLoad);
NFS_BIND_CODE(0x005a64f0, nfs::frontend::HudResourceManager::CompleteResourceFileLoad);
NFS_DIAGNOSTIC_CODE(0x005a64f0, nfs::frontend::HudResourceManager::CompleteResourceFileLoad);
