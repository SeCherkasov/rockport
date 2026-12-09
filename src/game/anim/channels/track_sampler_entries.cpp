#include "game/anim/channels/track_samplers.h"
#include "game/anim/channels/quantised_channel_accumulator.h"
#include "core/hook.h"

namespace nfs::anim {
__attribute__((naked)) unsigned
ScalarTrackSampler::Interpolate(const TrackInterpolationPacket*) {
    asm volatile(
        "mov 4(%%esp),%%edx\n\t"
        "push 24(%%edx)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 20(%%edx)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push $1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 16(%%edx)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 12(%%edx)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        // Preserve full incoming EAX on the accepted equal-frame path.
        "mov 8(%%edx),%%eax\n\t"
        "add $1,%%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 8(%%edx)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov 4(%%edx),%%ecx\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push $0\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov (%%edx),%%ecx\n\t"
        "mov 4(%%edx),%%edx\n\t"
        "call %P[accumulate]\n\t"
        ".cfi_adjust_cfa_offset -36\n\t"
        "ret\n\t"
        : : [accumulate] "i"(&QuantisedChannelAccumulator::Accumulate) : "memory");
}

__attribute__((naked)) unsigned NFS_THISCALL
ScalarTrackSampler::Sample(void*, float, void*, void*) {
    asm volatile(
        "mov 12(%%esp),%%eax\n\t"
        "sub $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset 12\n\t"
        "test %%eax,%%eax\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-20\n\t"
        "mov %%ecx,%%esi\n\t"
        "jne 2f\n\t"
        ".cfi_remember_state\n\t"
        // Preparation clears a previous selector and captures original S4
        // BEFORE the three conditional homes. Its private stack is below
        // all future homes and the original outgoing-packet reserve.
        "sub $48,%%esp\n\t"
        ".cfi_adjust_cfa_offset 48\n\t"
        "lea 68(%%esp),%%edx\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[prepare]\n\t"
        "add $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "add $48,%%esp\n\t"
        ".cfi_adjust_cfa_offset -48\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-24\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-28\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-32\n\t"
        // F is now actual S-1Ch. Keep the original nine-word outgoing
        // packet area below it, including the actual F-4 factor cell.
        "sub $36,%%esp\n\t"
        ".cfi_adjust_cfa_offset 36\n\t"
        "lea 36(%%esp),%%edx\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "add $36,%%esp\n\t"
        ".cfi_adjust_cfa_offset -36\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "movb $1,%%al\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret $12\n\t"
        ".cfi_restore_state\n\t"
        "2:\n\t"
        // Full physical reply passes through the existing pinned provider.
        // Output precedes PUSH held selector; time is read after that PUSH.
        "mov 24(%%esp),%%edx\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov 24(%%esp),%%eax\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov %%esi,%%ecx\n\t"
        "call %P[pinned]\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret $12\n\t"
        : : [prepare] "i"(&ScalarTrackSampler::Prepare),
            [body] "i"(&ScalarTrackSampler::Run),
            [pinned] "i"(&ScalarTrackSampler::SamplePinned) : "memory");
}

__attribute__((naked)) unsigned NFS_THISCALL
FourWordTrackSampler::Sample(void*, float, void*, void*) {
    asm volatile(
        "mov 12(%%esp),%%eax\n\t"
        "sub $32,%%esp\n\t"
        ".cfi_adjust_cfa_offset 32\n\t"
        "test %%eax,%%eax\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-40\n\t"
        "mov %%ecx,%%esi\n\t"
        "jne 2f\n\t"
        ".cfi_remember_state\n\t"
        "sub $48,%%esp\n\t"
        ".cfi_adjust_cfa_offset 48\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[prepare]\n\t"
        "add $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "add $48,%%esp\n\t"
        ".cfi_adjust_cfa_offset -48\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-44\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-48\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-52\n\t"
        // F=S-30h, with the native far endpoint at F20..F2F. Realigning
        // helpers and their packets are below the preserved native area.
        "sub $36,%%esp\n\t"
        ".cfi_adjust_cfa_offset 36\n\t"
        "lea 36(%%esp),%%eax\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "add $36,%%esp\n\t"
        ".cfi_adjust_cfa_offset -36\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "movb $1,%%al\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "add $32,%%esp\n\t"
        ".cfi_adjust_cfa_offset -32\n\t"
        "ret $12\n\t"
        ".cfi_restore_state\n\t"
        "2:\n\t"
        // Both late actual output/time reads precede the held-selector PUSH.
        "mov 44(%%esp),%%ecx\n\t"
        "mov 40(%%esp),%%edx\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov %%esi,%%ecx\n\t"
        "call %P[pinned]\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "add $32,%%esp\n\t"
        ".cfi_adjust_cfa_offset -32\n\t"
        "ret $12\n\t"
        : : [prepare] "i"(&FourWordTrackSampler::Prepare),
            [body] "i"(&FourWordTrackSampler::Run),
            [pinned] "i"(&FourWordTrackSampler::SamplePinned) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x004a8ba0, nfs::anim::ScalarTrackSampler::Sample);
NFS_DIAGNOSTIC_CODE(0x004a8ba0, nfs::anim::ScalarTrackSampler::Sample);
NFS_BIND_CODE(0x004a8d70, nfs::anim::FourWordTrackSampler::Sample);
NFS_DIAGNOSTIC_CODE(0x004a8d70, nfs::anim::FourWordTrackSampler::Sample);

namespace nfs::anim {

// Scalar, rotation and quantised channels share this resource slot even
// though the concrete resource type depends on the sampler.
struct TrackResourceBinding {
    unsigned char unknown00[0x0c];
    void* resource;
};
static_assert(offsetof(TrackResourceBinding, resource) == 0x0c);

enum class TrackResourceSlot { Primary, Alternate, TurnPlanar };

template <TrackResourceSlot Slot>
__attribute__((noipa))
void* NFS_THISCALL ReadTrackResource(const TrackResourceBinding* channel) {
    void* resource;
    __builtin_memcpy(&resource, reinterpret_cast<const unsigned char*>(channel) +
                         offsetof(TrackResourceBinding, resource), sizeof resource);
    return resource;
}

struct __attribute__((may_alias)) TrackResourceHeader {
    unsigned unknown_00;
    unsigned header;
};
static_assert(offsetof(TrackResourceHeader, header) == 4);

// Distinct table slots use the same resource prefix.
enum class TrackHeaderSlot { PackedClip, AlternateClip, ChildGroup };
template <TrackHeaderSlot Slot>
__attribute__((noipa))
unsigned NFS_THISCALL ReadTrackResourceHeader(const TrackResourceBinding* channel) {
    const TrackResourceHeader* resource;
    __builtin_memcpy(&resource, reinterpret_cast<const unsigned char*>(channel) +
                         offsetof(TrackResourceBinding, resource), sizeof resource);
    return resource->header;
}

// The native setter leaves the incoming resource word in EAX after the store.
// Keep the virtual entry identities of each channel's table.
template <unsigned Table>
__attribute__((noipa))
void* NFS_THISCALL WriteTrackResource(TrackResourceBinding* channel, void* resource) {
    __builtin_memcpy(reinterpret_cast<unsigned char*>(channel) +
                         offsetof(TrackResourceBinding, resource), &resource, sizeof resource);
    return resource;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00494700, nfs::anim::ReadTrackResource<nfs::anim::TrackResourceSlot::Primary>);
NFS_DIAGNOSTIC_CODE(0x00494700, nfs::anim::ReadTrackResource<nfs::anim::TrackResourceSlot::Primary>);
NFS_BIND_CODE(0x00494710, nfs::anim::ReadTrackResource<nfs::anim::TrackResourceSlot::Alternate>);
NFS_DIAGNOSTIC_CODE(0x00494710, nfs::anim::ReadTrackResource<nfs::anim::TrackResourceSlot::Alternate>);
NFS_BIND_CODE(0x0049a340, nfs::anim::ReadTrackResource<nfs::anim::TrackResourceSlot::TurnPlanar>);
NFS_DIAGNOSTIC_CODE(0x0049a340, nfs::anim::ReadTrackResource<nfs::anim::TrackResourceSlot::TurnPlanar>);

NFS_BIND_CODE(0x004946f0, nfs::anim::WriteTrackResource<0x00895720u>);
NFS_DIAGNOSTIC_CODE(0x004946f0, nfs::anim::WriteTrackResource<0x00895720u>);
NFS_BIND_CODE(0x00496ba0, nfs::anim::WriteTrackResource<0x00895868u>);
NFS_DIAGNOSTIC_CODE(0x00496ba0, nfs::anim::WriteTrackResource<0x00895868u>);
NFS_BIND_CODE(0x00497a20, nfs::anim::WriteTrackResource<0x00895908u>);
NFS_DIAGNOSTIC_CODE(0x00497a20, nfs::anim::WriteTrackResource<0x00895908u>);
NFS_BIND_CODE(0x00498f10, nfs::anim::WriteTrackResource<0x00895998u>);
NFS_DIAGNOSTIC_CODE(0x00498f10, nfs::anim::WriteTrackResource<0x00895998u>);
NFS_BIND_CODE(0x0049ae70, nfs::anim::WriteTrackResource<0x00895b60u>);
NFS_DIAGNOSTIC_CODE(0x0049ae70, nfs::anim::WriteTrackResource<0x00895b60u>);
NFS_BIND_CODE(0x0049bdb0, nfs::anim::WriteTrackResource<0x00895bb0u>);
NFS_DIAGNOSTIC_CODE(0x0049bdb0, nfs::anim::WriteTrackResource<0x00895bb0u>);

NFS_BIND_CODE(0x0049aed0, nfs::anim::ReadTrackResourceHeader<nfs::anim::TrackHeaderSlot::PackedClip>);
NFS_DIAGNOSTIC_CODE(0x0049aed0, nfs::anim::ReadTrackResourceHeader<nfs::anim::TrackHeaderSlot::PackedClip>);
NFS_BIND_CODE(0x0049be00, nfs::anim::ReadTrackResourceHeader<nfs::anim::TrackHeaderSlot::AlternateClip>);
NFS_DIAGNOSTIC_CODE(0x0049be00, nfs::anim::ReadTrackResourceHeader<nfs::anim::TrackHeaderSlot::AlternateClip>);
NFS_BIND_CODE(0x004a0730, nfs::anim::ReadTrackResourceHeader<nfs::anim::TrackHeaderSlot::ChildGroup>);
NFS_DIAGNOSTIC_CODE(0x004a0730, nfs::anim::ReadTrackResourceHeader<nfs::anim::TrackHeaderSlot::ChildGroup>);
