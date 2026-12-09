#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/audio/effects/sfx_object.h"
#include "core/hash.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::hash { unsigned long long Hash64String(const char*); }
namespace nfs::audio {
struct __attribute__((may_alias)) PursuitTrackKey {
    unsigned keyLow;
    unsigned keyHigh;
    unsigned keyHash;
    const char* name;
};
static_assert(sizeof(PursuitTrackKey) == 16);
static_assert(offsetof(PursuitTrackKey, name) == 12);
namespace {
struct __attribute__((may_alias)) TrackModeSource {
    unsigned char unknown_00[0x64];
    int mode;
};
} // namespace

unsigned SFXObj_PFEATrax::BuildTrackKey(const char* name, PursuitTrackKey* key) {
    auto* const packet = static_cast<volatile PursuitTrackKey*>(key);
    const unsigned long long wide = hash::Hash64String(name);
    packet->keyLow = static_cast<unsigned>(wide);
    packet->keyHigh = static_cast<unsigned>(wide >> 32);
    const unsigned narrow = HashString(name);
    packet->keyHash = narrow;
    packet->name = name;
    return narrow;
}

unsigned SFXObj_PFEATrax::SynchronizeTrackMode(SFXObj_PFEATrax* self) {
    auto* const world = *reinterpret_cast<TrackModeSource* volatile*>(NFS_AT(bss_00911FA8));
    const int mode = static_cast<volatile TrackModeSource*>(world)->mode;
    auto* const owner = static_cast<volatile SFXObj_PFEATrax*>(self);
    // The Post callback may replace both settings and flags. Native observes
    // mode before reading the flags, then changes only the track-mode bit.
    const unsigned flags = owner->field_114;
    const unsigned updated = mode == 1 ? flags | 2u : flags & 0xfffffffdu;
    owner->field_114 = updated;
    return updated;
}

unsigned NFS_THISCALL SFXObj_PFEATrax::AnnounceTrack(SFXObj_PFEATrax*) {
    asm volatile(
        "mov %[gate],%%eax\n\ttest %%eax,%%eax\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\tmov %%ecx,%%ebx\n\tje 1f\n\t"
        "mov 56(%%ebx),%%edi\n\tpush $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tpush $5\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $7\n\t.cfi_adjust_cfa_offset 4\n\tsub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\tmov %%esp,%%esi\n\t"
        // The key is built in the native Post packet. Hash-call arguments
        // use private worker frames below this explicit separation.
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[key]\n\tadd $104,%%esp\n\t.cfi_adjust_cfa_offset -104\n\t"
        "mov %%ebx,%%ecx\n\tcall %P[post]\n\t.cfi_adjust_cfa_offset -32\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\tpush %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[mode]\n\tadd $100,%%esp\n\t.cfi_adjust_cfa_offset -100\n\t"
        "1: pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        :: [gate] "m"(*reinterpret_cast<void* volatile*>(NFS_AT(data_008F86FC))),
           [key] "i"(&BuildTrackKey), [post] "i"(&SFXObj::PostAsset),
           [mode] "i"(&SynchronizeTrackMode) : "memory", "cc");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004e7b50, nfs::audio::SFXObj_PFEATrax::AnnounceTrack);
NFS_DIAGNOSTIC_CODE(0x004e7b50, nfs::audio::SFXObj_PFEATrax::AnnounceTrack);
