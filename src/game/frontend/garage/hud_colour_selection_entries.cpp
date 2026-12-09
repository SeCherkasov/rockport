#include "game/frontend/garage/hud_colour_selection_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::hud_colour_entries {
HudColourSelectionScreen* NFS_THISCALL Initialize(void* self, const void* setup) {
    return static_cast<HudColourSelectionScreen*>(self)->Initialize(setup);
}
void NFS_THISCALL Destroy(void* self) {
    static_cast<HudColourSelectionScreen*>(self)->Destroy();
}
void NFS_THISCALL Setup(void* self) {
    static_cast<HudColourSelectionScreen*>(self)->Setup();
}
void NFS_THISCALL Rows(void* self) {
    static_cast<HudColourSelectionScreen*>(self)->RebuildColourRows();
}
void StepBorrowed(HudColourSelectionScreen* self, volatile unsigned* direction) {
    self->StepColour(*direction);
}
void NFS_THISCALL CarColours(void* self) {
    static_cast<HudColourSelectionScreen*>(self)->PublishCarColours();
}
void NFS_THISCALL Header(void* self) {
    static_cast<HudColourSelectionScreen*>(self)->RefreshHeader();
}
void NotifyBorrowed(HudColourSelectionScreen* self, const volatile unsigned* arguments) {
    self->HandleMessage(arguments);
}
HudColourSelectionScreen* DeleteBorrowed(HudColourSelectionScreen* self,
                                        const volatile unsigned* flags) {
    return self->Delete(*flags);
}

// The base callback receives all four original words; scalar flags and factory
// setup remain actual incoming cells across Destroy and Allocate respectively.
__attribute__((naked, noipa)) void NFS_THISCALL Notify(void*, unsigned, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
        :: "i"(&NotifyBorrowed) : "memory");
}
// ElementOrigin writes its first down result into native Step's original S+4.
__attribute__((naked, noipa)) void NFS_THISCALL Step(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: "i"(&StepBorrowed) : "memory");
}
__attribute__((naked, noipa)) HudColourSelectionScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked, noipa)) HudColourSelectionScreen* Create(const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&HudColourSelectionScreen::Create) : "memory");
}
} // namespace nfs::frontend::hud_colour_entries

#define HUD_COLOUR_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::hud_colour_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::hud_colour_entries::name)
HUD_COLOUR_ENTRY(0x007c02a0, Initialize);
HUD_COLOUR_ENTRY(0x007bd780, Destroy);
HUD_COLOUR_ENTRY(0x007c0330, Delete);
HUD_COLOUR_ENTRY(0x00571860, Create);
HUD_COLOUR_ENTRY(0x007bd800, Notify);
HUD_COLOUR_ENTRY(0x007bda00, Setup);
HUD_COLOUR_ENTRY(0x007b2090, Step);
HUD_COLOUR_ENTRY(0x007b7ac0, Rows);
HUD_COLOUR_ENTRY(0x007b21b0, CarColours);
HUD_COLOUR_ENTRY(0x007b25e0, Header);
#undef HUD_COLOUR_ENTRY
