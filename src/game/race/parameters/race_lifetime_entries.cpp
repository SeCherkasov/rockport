#include "game/race/parameters/custom_race.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"

namespace nfs::attrib {
void* NFS_THISCALL ConstructRaceRecord_602590(void* self, unsigned key, void* packed) {
    return static_cast<race::RaceParameters*>(self)->Initialize(
        key, static_cast<race::PackedRaceRecord*>(packed));
}
void* NFS_THISCALL ConstructRaceCustom_602680(void* self, void* source) {
    return static_cast<race::CustomRace*>(self)->Initialize(
        static_cast<race::RaceParameters*>(source));
}
}  // namespace nfs::attrib

namespace nfs::race {
void NFS_THISCALL Destroy_5e3a20(void* self) { static_cast<RaceParameters*>(self)->Destroy(); }
attrib::CollectionHandle* NFS_THISCALL Open_5e3a70(void* self) {
    return static_cast<RaceParameters*>(self)->EnsureAttributes();
}
namespace {

CustomRace* __attribute__((noipa, force_align_arg_pointer)) DeleteStorage(
    CustomRace* self, const volatile unsigned char* flags) {
    self->Destroy();
    if ((*flags & 1u) != 0 && self != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(CustomRace), nullptr);
    }
    return self;
}

}  // namespace

// Keep the incoming flags byte live until destruction returns.
CustomRace* NFS_THISCALL CustomRace::Delete(CustomRace*, unsigned) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        :: "i"(&DeleteStorage) : "memory");
}

void NFS_THISCALL Destroy_5e3b00(void* self) { static_cast<CustomRace*>(self)->Destroy(); }
void* NFS_THISCALL Delete_5e9980(void* self, unsigned flags) {
    return static_cast<RaceParameters*>(self)->Delete(flags);
}
unsigned char NFS_THISCALL GRaceCustom_SetReversed(void* self, unsigned char value) {
    static_cast<CustomRace*>(self)->SetReversed(value);
    return value;
}
unsigned NFS_THISCALL GRaceCustom_SetNumOpponents(void* self, unsigned value) {
    static_cast<CustomRace*>(self)->SetOpponentCount(value);
    return value;
}
}  // namespace nfs::race

NFS_BIND_CODE(0x00602590, nfs::attrib::ConstructRaceRecord_602590);
NFS_DIAGNOSTIC_CODE(0x00602590, nfs::attrib::ConstructRaceRecord_602590);
NFS_BIND_CODE(0x00602680, nfs::attrib::ConstructRaceCustom_602680);
NFS_DIAGNOSTIC_CODE(0x00602680, nfs::attrib::ConstructRaceCustom_602680);
NFS_BIND_CODE(0x005e3a20, nfs::race::Destroy_5e3a20);
NFS_DIAGNOSTIC_CODE(0x005e3a20, nfs::race::Destroy_5e3a20);
NFS_BIND_CODE(0x005e3a70, nfs::race::Open_5e3a70);
NFS_DIAGNOSTIC_CODE(0x005e3a70, nfs::race::Open_5e3a70);
NFS_BIND_CODE(0x005e3b00, nfs::race::Destroy_5e3b00);
NFS_DIAGNOSTIC_CODE(0x005e3b00, nfs::race::Destroy_5e3b00);
NFS_BIND_CODE(0x005e9980, nfs::race::Delete_5e9980);
NFS_DIAGNOSTIC_CODE(0x005e9980, nfs::race::Delete_5e9980);
NFS_BIND_CODE(0x005dce50, nfs::race::GRaceCustom_SetReversed);
NFS_DIAGNOSTIC_CODE(0x005dce50, nfs::race::GRaceCustom_SetReversed);
NFS_BIND_CODE(0x005dce60, nfs::race::GRaceCustom_SetNumOpponents);
NFS_DIAGNOSTIC_CODE(0x005dce60, nfs::race::GRaceCustom_SetNumOpponents);
NFS_BIND_CODE(0x005e99e0, nfs::race::CustomRace::Delete);
NFS_DIAGNOSTIC_CODE(0x005e99e0, nfs::race::CustomRace::Delete);
