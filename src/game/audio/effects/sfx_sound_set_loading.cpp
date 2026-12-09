#include "game/audio/effects/sfx_object.h"
#include "game/audio/banks/effect_bank_catalog.h"
#include "core/hash.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::hash { unsigned long long Hash64String(const char*); }
namespace nfs::audio {
struct __attribute__((may_alias)) SfxSetEntryKey {
    unsigned low;
    unsigned high;
    unsigned hash;
    const char* name;
};
static_assert(sizeof(SfxSetEntryKey) == 16);
static_assert(offsetof(SfxSetEntryKey, name) == 12);

unsigned SFXObj::BuildSetEntryKey(const char* name, SfxSetEntryKey* key) {
    auto* const packet = static_cast<volatile SfxSetEntryKey*>(key);
    const unsigned long long wide = hash::Hash64String(name);
    // Publish the wide key before the second hash callback can observe it.
    packet->low = static_cast<unsigned>(wide);
    packet->high = static_cast<unsigned>(wide >> 32);
    const unsigned hash = HashString(name);
    packet->hash = hash;
    packet->name = name;
    return hash;
}

unsigned NFS_THISCALL SFXObj::LoadSoundSet(SFXObj*) {
    asm volatile(
        // Keep all four native saved homes and the held owner. A callback
        // may change the next catalog name or any saved-register cell.
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-20\n\t"
        "mov %%ecx,%%ebp\n\tmov $%c[first],%%ebx\n\t"
        "1: mov (%%ebx),%%edi\n\t"
        "push $1\n\t.cfi_adjust_cfa_offset 4\n\tpush $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $5\n\t.cfi_adjust_cfa_offset 4\n\tpush $12\n\t.cfi_adjust_cfa_offset 4\n\t"
        "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\tmov %%esp,%%esi\n\t"
        // The eight Post words occupy native S-48..S-17 every iteration.
        // Hash calls use a private aligned worker frame below this packet.
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[key]\n\tadd $104,%%esp\n\t.cfi_adjust_cfa_offset -104\n\t"
        "mov %%ebp,%%ecx\n\tcall %P[post]\n\t.cfi_adjust_cfa_offset -32\n\t"
        // The signed native cursor comparison leaves the last Post EAX
        // untouched, including its upper bits; no void return is invented.
        "add $4,%%ebx\n\tcmp $%c[limit],%%ebx\n\tjl 1b\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        :: [first] "i"(NFS_AT_INT(data_008EFCC0)),
           [limit] "i"(NFS_AT_INT(data_008EFCC0, sizeof(EffectBankNameArray))),
           [key] "i"(&BuildSetEntryKey), [post] "i"(&PostAsset)
        : "memory", "cc");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004e7390, nfs::audio::SFXObj::LoadSoundSet);
NFS_DIAGNOSTIC_CODE(0x004e7390, nfs::audio::SFXObj::LoadSoundSet);
