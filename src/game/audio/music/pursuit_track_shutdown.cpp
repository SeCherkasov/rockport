#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/legacy/cpathline.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/memory/release_transport.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
// The current index selects overlapping owner-resident records, 0x74 apart.
// Only these two words of each record are read by track shutdown.
struct __attribute__((may_alias)) PursuitTrackStopView {
    unsigned playback;
    unsigned char unknown_04[0x14];
    unsigned channelMask;
};
static_assert(offsetof(PursuitTrackStopView, channelMask) == 0x18);
volatile PursuitTrackStopView* TrackStopView(SFXObj_PFEATrax* owner, unsigned offset) {
    return reinterpret_cast<volatile PursuitTrackStopView*>(
        reinterpret_cast<unsigned>(owner) + offset + 0x34u);
}
} // namespace

unsigned long long SFXObj_PFEATrax::ReadCurrentChannelMask(SFXObj_PFEATrax* owner) {
    const unsigned current = static_cast<volatile SFXObj_PFEATrax*>(owner)->field_13c;
    const unsigned offset = current * 0x74u;
    const unsigned mask = TrackStopView(owner, offset)->channelMask;
    // Low EAX is the original wrapped record offset at the PATH_stop call;
    // high EDX transports the held mask without another aliasable cell.
    return (static_cast<unsigned long long>(mask) << 32) | offset;
}
unsigned long long SFXObj_PFEATrax::ClearStoppedTrackAndHoldBuffer(
    SFXObj_PFEATrax* owner, unsigned reply) {
    auto* const fields = static_cast<volatile SFXObj_PFEATrax*>(owner);
    // PATH_stop may change the current track. Clear the newly selected record.
    const unsigned current = fields->field_13c;
    TrackStopView(owner, current * 0x74u)->playback = 0;
    const unsigned buffer = static_cast<unsigned>(fields->field_154);
    return (static_cast<unsigned long long>(buffer) << 32) | reply;
}

unsigned NFS_THISCALL SFXObj_PFEATrax::ShutdownCurrentTrack(SFXObj_PFEATrax*) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\tmov %%ecx,%%esi\n\t"
        // Read the current record before the original EDI save home exists.
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[mask]\n\tadd $100,%%esp\n\t.cfi_adjust_cfa_offset -100\n\tmov %%edx,%%ecx\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[stop]\n\t"
        // Keep PATH_stop's original outgoing word until both late owner reads.
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[clear]\n\t"
        "add $104,%%esp\n\t.cfi_adjust_cfa_offset -104\n\tmov %%edx,%%edi\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\ttest %%edi,%%edi\n\t"
        "movl $-2,0x150(%%esi)\n\tje 1f\n\t"
        "mov %%edi,%%ecx\n\tcall %P[destroy]\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[release]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        // This late POP precedes the buffer-slot publication, even when aliased.
        "1: pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "movl $0,0x154(%%esi)\n\tpop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        // Preserve the physical reply (including a void provider's EAX) and
        // the original return cell through the accepted callback tail.
        "jmp %P[finish]"
        :: [mask] "i"(&ReadCurrentChannelMask), [clear] "i"(&ClearStoppedTrackAndHoldBuffer),
           [stop] "i"(&AudioGroupRegistry::StopTracks), [destroy] "i"(&cPathLine::Destroy),
           [release] "i"(&::nfs::memory::runtime::ReleaseUnspecified), [finish] "i"(&SoundCallbackRegistry::Dispatch)
        : "memory", "cc");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004e7410, nfs::audio::SFXObj_PFEATrax::ShutdownCurrentTrack);
NFS_DIAGNOSTIC_CODE(0x004e7410, nfs::audio::SFXObj_PFEATrax::ShutdownCurrentTrack);
