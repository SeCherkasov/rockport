#include "game/anim/channels/quantised_track_channel.h"
#include "game/anim/original_data/objects.h"
#include "core/hook.h"
namespace nfs::anim {
QuantisedTrackChannel* QuantisedTrackChannel::Initialize(bool grouped) {
    unk_04 = 0;
    descriptor = nullptr;
    cachedFrame = -1;
    values = nullptr;
    selectedCount = 0;
    selectedIndices = nullptr;
    resetPending = 0;
    table = reinterpret_cast<void**>(grouped ? NFS_AT(rdata_00896098) : NFS_AT(rdata_00896048));
    unk_08 = grouped ? 0xbu : 0xau;
    return this;
}
namespace {
QuantisedTrackChannel* InitializeWordsBody(QuantisedTrackChannel* self) { return self->Initialize(false); }
QuantisedTrackChannel* InitializeFourWordsBody(QuantisedTrackChannel* self) { return self->Initialize(true); }
}
// Both native initializers leave ECX zero and return self in full EAX.
#define TRACK_INITIALIZER(name, body) \
__attribute__((naked,noipa)) QuantisedTrackChannel* NFS_THISCALL \
QuantisedTrackChannel::name(QuantisedTrackChannel*) { \
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t" \
        "xor %%ecx,%%ecx\n\tret" : : "i"(&body) : "memory"); \
}
TRACK_INITIALIZER(InitializeWords, InitializeWordsBody)
TRACK_INITIALIZER(InitializeFourWords, InitializeFourWordsBody)
#undef TRACK_INITIALIZER
}
NFS_BIND_CODE(0x004a87c0, nfs::anim::QuantisedTrackChannel::InitializeWords);
NFS_DIAGNOSTIC_CODE(0x004a87c0, nfs::anim::QuantisedTrackChannel::InitializeWords);
NFS_BIND_CODE(0x004a87f0, nfs::anim::QuantisedTrackChannel::InitializeFourWords);
NFS_DIAGNOSTIC_CODE(0x004a87f0, nfs::anim::QuantisedTrackChannel::InitializeFourWords);
