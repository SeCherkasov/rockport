#include "game/race/characters/gameplay_character.h"

#include "core/hook.h"
#include "game/memory/pools/fast_mem_object_lifetime.h"
#include "core/original.h"

namespace nfs::race {
void ReleaseVehicleBorrowed(GameplayCharacter::Interface* self,
                            volatile unsigned* argument) {
    GameplayCharacter::FromInterface(self)->ReleaseVehicle(*argument);
}

// Native 5F6EA8 reuses the original argument cell for the cache key.
__attribute__((naked, noipa)) void NFS_THISCALL Release_5f6e30(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&ReleaseVehicleBorrowed) : "memory");
}

unsigned NFS_THISCALL AdvanceSpawn_5fd820(void* self) {
    return static_cast<GameplayCharacter*>(self)->AdvanceSpawn() ? 1u : 0u;
}

void* NFS_THISCALL Construct_5ef450(void* self, void* description) {
    return static_cast<GameplayCharacter*>(self)->Initialize(
        static_cast<const unsigned*>(description));
}
void NFS_THISCALL Destroy_5e3b90(void* self) {
    static_cast<GameplayCharacter*>(self)->Destroy();
}
void NFS_THISCALL Unspawn_5eeb90(void* self) {
    static_cast<GameplayCharacter*>(self)->Unspawn();
}
void NFS_THISCALL Retire_5eec00(void* self) {
    static_cast<GameplayCharacter*>(self)->Retire();
}
void NFS_THISCALL PlaceAndRegister_601320(void* self, const unsigned* origin,
                                       const unsigned* heading, void* source, float scale) {
    static_cast<GameplayCharacter*>(self)->PlaceAndRegister(origin, heading, source, scale);
}
unsigned NFS_THISCALL GCharacter_GetSpawnedVehicle(void* self) {
    return reinterpret_cast<unsigned>(static_cast<GameplayCharacter*>(self)->SpawnedVehicle());
}
}
namespace nfs::sweep27 {
bool NFS_THISCALL GCharacter_IsNoLongerUseful(void* self) {
    return static_cast<race::GameplayCharacter*>(self)->IsNoLongerUseful();
}
}
namespace nfs::race {
namespace {
__attribute__((naked, noipa))
GameplayCharacter* NFS_THISCALL DeleteCharacterInterface(GameplayCharacter::Interface*, unsigned) {
    // 0x005E3C70 adjusts ECX without copying the original flag word.
    asm volatile("sub $%c0,%%ecx\n\tjmp %P1"
                 :: "i"(offsetof(GameplayCharacter, interface)),
                    "i"(&memory::FastMemObjectLifetime<GameplayCharacter>::DeleteEntry) : "memory");
    __builtin_unreachable();
}
}  // namespace
}  // namespace nfs::race

NFS_BIND_CODE(0x005ef450, nfs::race::Construct_5ef450);
NFS_DIAGNOSTIC_CODE(0x005ef450, nfs::race::Construct_5ef450);
NFS_BIND_CODE(0x005fd820, nfs::race::AdvanceSpawn_5fd820);
NFS_DIAGNOSTIC_CODE(0x005fd820, nfs::race::AdvanceSpawn_5fd820);
NFS_BIND_CODE(0x005e3b90, nfs::race::Destroy_5e3b90);
NFS_DIAGNOSTIC_CODE(0x005e3b90, nfs::race::Destroy_5e3b90);
NFS_BIND_CODE(0x005e9c70, nfs::memory::FastMemObjectLifetime<nfs::race::GameplayCharacter>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x005e9c70, nfs::memory::FastMemObjectLifetime<nfs::race::GameplayCharacter>::DeleteEntry);
NFS_BIND_CODE(0x005e3c70, nfs::race::DeleteCharacterInterface);
NFS_DIAGNOSTIC_CODE(0x005e3c70, nfs::race::DeleteCharacterInterface);
NFS_BIND_CODE(0x005eeb90, nfs::race::Unspawn_5eeb90);
NFS_DIAGNOSTIC_CODE(0x005eeb90, nfs::race::Unspawn_5eeb90);
NFS_BIND_CODE(0x005eec00, nfs::race::Retire_5eec00);
NFS_DIAGNOSTIC_CODE(0x005eec00, nfs::race::Retire_5eec00);
NFS_BIND_CODE(0x00601320, nfs::race::PlaceAndRegister_601320);
NFS_DIAGNOSTIC_CODE(0x00601320, nfs::race::PlaceAndRegister_601320);
NFS_BIND_CODE(0x005dd290, nfs::race::GCharacter_GetSpawnedVehicle);
NFS_DIAGNOSTIC_CODE(0x005dd290, nfs::race::GCharacter_GetSpawnedVehicle);
NFS_BIND_CODE(0x005eb800, nfs::sweep27::GCharacter_IsNoLongerUseful);
NFS_DIAGNOSTIC_CODE(0x005eb800, nfs::sweep27::GCharacter_IsNoLongerUseful);

NFS_BIND_CODE(0x005f6e30, nfs::race::Release_5f6e30);
NFS_DIAGNOSTIC_CODE(0x005f6e30, nfs::race::Release_5f6e30);

namespace nfs::race {
GameplayObjectKind NFS_THISCALL GameplayCharacter::KindEntry(GameplayObject*) {
    return kKind;
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005e3c20, nfs::race::GameplayCharacter::KindEntry);
NFS_DIAGNOSTIC_CODE(0x005e3c20, nfs::race::GameplayCharacter::KindEntry);
