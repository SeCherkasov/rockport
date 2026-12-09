#include "game/lua/bindings/character_simulation_bindings.h"
#include "core/hook.h"

namespace nfs::lua {
// The owner must read the trailing input words after callbacks. Pass the
// original contiguous cdecl cells, not a copied argument packet.
#define NFS_CHARACTER_INCOMING(method, params, body) \
void __attribute__((naked, noipa)) CharacterSimulationBindings::method params { \
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t" \
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t" \
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[callee]\n\t" \
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret" \
        : : [callee] "i"(&CharacterSimulationBindings::body) : "memory"); \
}
NFS_CHARACTER_INCOMING(SpawnCharacter, (void*, void*, void*, float), SpawnCharacterIncoming)
NFS_CHARACTER_INCOMING(SpawnCop, (void*, const char*, unsigned, unsigned), SpawnCopIncoming)
NFS_CHARACTER_INCOMING(SendStimulus, (void*, const char*), SendStimulusIncoming)
#undef NFS_CHARACTER_INCOMING
} // namespace nfs::lua

NFS_BIND_CODE(0x00604d40, nfs::lua::CharacterSimulationBindings::SpawnCharacter);
NFS_DIAGNOSTIC_CODE(0x00604d40, nfs::lua::CharacterSimulationBindings::SpawnCharacter);
NFS_BIND_CODE(0x00604da0, nfs::lua::CharacterSimulationBindings::UnspawnCharacter);
NFS_DIAGNOSTIC_CODE(0x00604da0, nfs::lua::CharacterSimulationBindings::UnspawnCharacter);
NFS_BIND_CODE(0x0060a670, nfs::lua::CharacterSimulationBindings::SpawnCop);
NFS_DIAGNOSTIC_CODE(0x0060a670, nfs::lua::CharacterSimulationBindings::SpawnCop);
NFS_BIND_CODE(0x0060a6e0, nfs::lua::CharacterSimulationBindings::SendStimulus);
NFS_DIAGNOSTIC_CODE(0x0060a6e0, nfs::lua::CharacterSimulationBindings::SendStimulus);
