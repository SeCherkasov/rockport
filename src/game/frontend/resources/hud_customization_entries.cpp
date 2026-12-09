#include "game/frontend/resources/hud_customization.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::hud_customization_entries {
void* __attribute__((noipa, force_align_arg_pointer)) ResolveBody(volatile unsigned* incoming) {
    return HudCustomization::ResolvePartArguments(incoming);
}
unsigned __attribute__((noipa, force_align_arg_pointer)) ColourBody(volatile unsigned* incoming) {
    return HudCustomization::ReadColourArguments(incoming);
}
unsigned __attribute__((noipa, force_align_arg_pointer)) PathBody(volatile unsigned* incoming) {
    return HudCustomization::WritePathArguments(incoming);
}
void* __attribute__((naked, noipa)) Resolve(int, int) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ResolveBody) : "eax", "memory");
}
unsigned __attribute__((naked, noipa)) Colour(int, int) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ColourBody) : "eax", "memory");
}
unsigned __attribute__((naked, noipa)) Path(int, char*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PathBody) : "eax", "memory");
}
}
NFS_BIND_CODE(0x0058c760, nfs::frontend::hud_customization_entries::Resolve);
NFS_DIAGNOSTIC_CODE(0x0058c760, nfs::frontend::hud_customization_entries::Resolve);
NFS_BIND_CODE(0x0058c810, nfs::frontend::hud_customization_entries::Colour);
NFS_DIAGNOSTIC_CODE(0x0058c810, nfs::frontend::hud_customization_entries::Colour);
NFS_BIND_CODE(0x0058c8b0, nfs::frontend::hud_customization_entries::Path);
NFS_DIAGNOSTIC_CODE(0x0058c8b0, nfs::frontend::hud_customization_entries::Path);
