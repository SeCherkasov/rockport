#include "game/frontend/map/world_map_screen.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend::world_map_entries {
WorldMapScreen* NFS_THISCALL Initialize(void* screen, void* setup) {
    return static_cast<WorldMapScreen*>(screen)->Initialize(setup);
}
void NFS_THISCALL Destroy(void* screen) { static_cast<WorldMapScreen*>(screen)->Destroy(); }
void NFS_THISCALL Notify(void* screen, unsigned message, void* first, void* second, void* third) {
    static_cast<WorldMapScreen*>(screen)->HandleMessage(message, first, second, third);
}
void NFS_THISCALL Setup(void* screen) { static_cast<WorldMapScreen*>(screen)->Setup(); }
void NFS_THISCALL Prompts(void* screen) { static_cast<WorldMapScreen*>(screen)->PublishPrompts(); }
WorldMapScreen* DeleteBorrowed(WorldMapScreen* screen, const volatile unsigned* flags) {
    return screen->Delete(*flags);
}
// Scalar deletion reads the original low flag byte after the complete destructor.
__attribute__((naked, noipa)) WorldMapScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteBorrowed) : "memory");
}
// Allocation precedes the native factory's read of its physical setup word.
__attribute__((naked, noipa)) WorldMapScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&WorldMapScreen::Create) : "memory");
}
void AddIconsBorrowed(WorldMapScreen* screen, const volatile unsigned* kind) {
    screen->AddIconsBorrowed(*kind);
}
// The original kind word is reread after the gather/hash/icon callbacks.
__attribute__((naked, noipa)) void NFS_THISCALL AddIcons(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&AddIconsBorrowed) : "memory");
}
void NFS_THISCALL Locations(void* screen) { static_cast<WorldMapScreen*>(screen)->ShowLocations(); }
void NFS_THISCALL Events(void* screen) { static_cast<WorldMapScreen*>(screen)->ShowEvents(); }
void NFS_THISCALL Pursuit(void* screen) { static_cast<WorldMapScreen*>(screen)->ShowPursuit(); }
} // namespace nfs::frontend::world_map_entries

#define WORLD_MAP_ENTRY(address, entry) \
    NFS_BIND_CODE(address, nfs::frontend::world_map_entries::entry); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::world_map_entries::entry)
WORLD_MAP_ENTRY(0x005614d0, Initialize);
WORLD_MAP_ENTRY(0x00548600, Destroy);
WORLD_MAP_ENTRY(0x00552c90, Delete);
WORLD_MAP_ENTRY(0x00570d80, Create);
WORLD_MAP_ENTRY(0x0055b0c0, Notify);
WORLD_MAP_ENTRY(0x0055b8c0, Setup);
WORLD_MAP_ENTRY(0x005488b0, Prompts);
WORLD_MAP_ENTRY(0x005486a0, AddIcons);
WORLD_MAP_ENTRY(0x00548770, Locations);
WORLD_MAP_ENTRY(0x005487a0, Events);
WORLD_MAP_ENTRY(0x00548810, Pursuit);
#undef WORLD_MAP_ENTRY
