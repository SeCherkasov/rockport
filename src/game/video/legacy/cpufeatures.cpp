#include "game/thread/processor_identity_text.h"
#include "game/video/vp6/vp6_block_routines.h"
#include "game/runtime/processor_features.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The movie decoder's view of the processor: a cycle-counter stamp that
// the frame timing reads (video/deliverframe.cpp, video/measureclock.cpp,
// video/frametiming.cpp), and the probe that picks the widest inverse
// transform. Frame timing retains its original serializing timestamp
// sequence; routine selection uses the shared CPUID transport.

namespace nfs::video {
namespace {

const char* const kIntelVendor = ::nfs::thread::IntelVendor();
const char* const kAmdVendor = ::nfs::thread::AmdVendor();

}  // namespace

// 0x007FDD78, 29 bytes. The low word of the time-stamp counter into
// `*stamp`. The original brackets `cpuid; rdtsc` with `pusha`/`popa`: the
// `cpuid` is only a serialising barrier (its leaf is whatever eax holds),
// and `popa` puts every register back, so the counter leaves the bracket
// through memory -- a local slot at [ebp-0x4] there, a local addressed
// through edi here, since esp moves under `pusha`. Its eax on return is
// `stamp`; all three callers declare it void and none reads it. Cdecl,
// `ebp` frame, bare `ret`.
void TimeStamp_7fdd78(unsigned* stamp) {
    unsigned low;
    __asm__ volatile(
        "pushal\n\t"
        "cpuid\n\t"
        "rdtsc\n\t"
        "movl %%eax,(%%edi)\n\t"
        "popal"
        :
        : "D"(&low)
        : "memory");
    *stamp = low;
}

// 0x00816752, 145 bytes (the database gives 206: it runs on over the SSE2
// probe at 0x008167E3 and the `emms; ret` at 0x0081681D, two bodies of
// their own). 1 when the vendor string of CPUID leaf 0 is "GenuineIntel"
// (0x008C1F40) or "AuthenticAMD" (0x008B9214), compared as twelve bytes
// by 0x007C9470, AND leaf 1 reports SSE2 (bit 26 of edx); 0 otherwise.
// The vendor is stored as ebx, edx, ecx -- the order it reads in.
//
// THE SEH FRAME IS NOT REPRODUCED. The original wraps the two `cpuid` in
// __try (`__SEH_prolog` 0x0085EB3C, filter at 0x008167C6 answering 1,
// handler at 0x008167D4 answering 0): the only thing it can catch is the
// #UD of `cpuid` on a processor that has none, which cannot run this
// game. We build without exceptions and put no record on fs:0.
//
// Cdecl, no words, bare `ret`.
int Vp6BlockRoutines::SupportsSse2Transform() {
    const auto identity = runtime::CpuId::Query(0, 0);
    const unsigned vendor[] = {identity.ebx, identity.edx, identity.ecx};
    const auto* text = reinterpret_cast<const char*>(vendor);
    if (str::bytes::ComparePrefix(text, kIntelVendor, 12) != 0 &&
        str::bytes::ComparePrefix(text, kAmdVendor, 12) != 0) {
        return 0;
    }
    constexpr unsigned kSse2 = 1u << 26;
    return (runtime::CpuId::Query(1, 0).edx & kSse2) != 0;
}

// 0x008066BB, 101 bytes (the byte table 0x00806730 and the jump table
// 0x00806720 follow it). The feature triple for the decoder: the index is
// 1, or 12 when 0x00816752 answers nonzero, and the byte table sends 1 to
// case 1 (0x008066E8: first 1, second and third 0) and 12 to case 3
// (0x0080670D: all three 1). No other index is reachable, so the switch
// is written as the two cases it can take. Stores in the original's
// order: first, second, third. Cdecl, three words, `ebp` frame, bare
// `ret`; eax is not read by any caller (all declare it void).
void Vp6BlockRoutines::ReadFeatures(int* first, int* second, int* third) {
    if (SupportsSse2Transform() != 0) {
        *first = 1;
        *second = 1;
        *third = 1;
    } else {
        *first = 1;
        *second = 0;
        *third = 0;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fdd78, nfs::video::TimeStamp_7fdd78);
NFS_DIAGNOSTIC_CODE(0x007fdd78, nfs::video::TimeStamp_7fdd78);
NFS_BIND_CODE(0x00816752, nfs::video::Vp6BlockRoutines::SupportsSse2Transform);
NFS_DIAGNOSTIC_CODE(0x00816752, nfs::video::Vp6BlockRoutines::SupportsSse2Transform);
NFS_BIND_CODE(0x008066bb, nfs::video::Vp6BlockRoutines::ReadFeatures);
NFS_DIAGNOSTIC_CODE(0x008066bb, nfs::video::Vp6BlockRoutines::ReadFeatures);
