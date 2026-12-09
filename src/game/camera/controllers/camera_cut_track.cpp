#if defined(__i386__)
#include "game/sim/cinematic_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/camera/controllers/camera_cut_track.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::math {
float NFS_THISCALL KeepEdx_ScaledGlobalCounterByFlag_46e290(void*);
}
namespace nfs::camera {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using RawWord = unsigned __attribute__((may_alias));

// Four existing virtual replies: each narrowing precedes the next callback.
long double MeasurePlayerDistance(void* world, long double fallback, float& done) {
    float endOrLength;
    long double result;
    asm volatile(
        "movl (%%ecx),%%eax\n\t"
        "fstp %%st(0)\n\tcall *0x48(%%eax)\n\t"
        "movl %%eax,%%esi\n\ttestl %%esi,%%esi\n\tje 1f\n\t"
        "movl (%%esi),%%edx\n\tmovl %%esi,%%ecx\n\tcall *0x28(%%edx)\n\t"
        "fstps %[end]\n\tmovl (%%esi),%%eax\n\tmovl %%esi,%%ecx\n\t"
        "call *0x20(%%eax)\n\tfsubrs %[end]\n\t"
        "movl (%%esi),%%edx\n\tmovl %%esi,%%ecx\n\tfstps %[done]\n\t"
        "call *0x24(%%edx)\n\tfstps %[end]\n\t"
        "movl (%%esi),%%eax\n\tmovl %%esi,%%ecx\n\tcall *0x20(%%eax)\n\t"
        "fsubrs %[end]\n\tfdivrs %[done]\n\tjmp 2f\n\t"
        "1: flds %[done]\n\t2:"
        : "=t"(result), "+c"(world), [done] "+m"(done), [end] "=m"(endOrLength)
        : "0"(fallback)
        : "eax", "edx", "esi", "memory", "cc");
    return result;
}
long double MeasureClockProgress(const CameraCutTrack* track, unsigned kind,
                                 long double fallback) {
    long double result;
    asm volatile(
        "flds 0x10(%%edx)\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjne 4f\n\tcmpl $2,%[kind]\n\tje 2f\n\t"
        "movb %[game],%%al\n\tfstp %%st(0)\n\ttestb %%al,%%al\n\tje 1f\n\t"
        "fildl %[gameTicks]\n\tfmuls %[scale]\n\tjmp 3f\n\t"
        "1: fildl %[realTicks]\n\tfmuls %[scale]\n\tjmp 3f\n\t"
        "2: movl %[manager],%%ecx\n\tfstp %%st(0)\n\tcall %c[clock]\n\t"
        "3: fsubs 0xc(%%edx)\n\tfdivs 0x10(%%edx)\n\t"
        "flds %[one]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\t"
        "testb $5,%%ah\n\tjp 4f\n\tfstp %%st(0)\n\tflds %[one]\n\t4:"
        : "=t"(result)
        : "0"(fallback), "d"(track), [kind] "r"(kind),
          [zero] "m"(Global<float>(NFS_AT(sharedFloatZero))),
          [one] "m"(Global<float>(NFS_AT(sharedUnitAndBaseInterface))),
          [scale] "m"(Global<float>(NFS_AT(sharedQuarterMillisecond))),
          [game] "m"(Global<unsigned char>(NFS_AT(iceManagerStorage, 0x78))),
          [gameTicks] "m"(Global<int>(NFS_AT(publishedWallClockTicks))),
          [realTicks] "m"(Global<int>(NFS_AT(publishedWorldClockTicks))),
          [manager] "i"(::nfs::copy::raw::iceManagerStorage),
          [clock] "i"(&math::KeepEdx_ScaledGlobalCounterByFlag_46e290)
        : "eax", "ecx", "st(1)", "memory", "cc");
    return result;
}

// FCOMP's ordered status and FUCOMPP's final rejection of NaN are deliberate.
bool RoundIntoUnitRange(long double raw, float& rounded) {
    unsigned char valid;
    asm volatile(
        "fsts %[rounded]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjne 1f\n\tflds %[rounded]\n\tflds %[one]\n\t"
        "fcomps %[rounded]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 2f\n\t"
        "fstp %%st(0)\n\tflds %[one]\n\tjmp 2f\n\t"
        "1: flds %[zero]\n\t2: flds %[rounded]\n\tfucompp\n\t"
        "fnstsw %%ax\n\ttestb $0x44,%%ah\n\tsetnp %[valid]"
        : [rounded] "=m"(rounded), [valid] "=qm"(valid)
        : "t"(raw), [zero] "m"(Global<float>(NFS_AT(sharedFloatZero))),
          [one] "m"(Global<float>(NFS_AT(sharedUnitAndBaseInterface)))
        : "eax", "st", "st(1)", "memory", "cc");
    return valid != 0;
}
bool KeyAtOrBelow(const volatile float& key, const volatile float& value) {
    unsigned short status;
    asm volatile("flds %[key]\n\tfcomps %[value]\n\tfnstsw %%ax"
        : "=a"(status) : [key] "m"(key), [value] "m"(value) : "st", "memory");
    const unsigned ordered = status & 0x4100u;
    return ordered == 0x0100u || ordered == 0x4000u;
}
void PublishFloat(float* output, const volatile float& source) {
    // Native outputs use FLD/FSTP, including the selected key's NaN behavior.
    asm volatile("flds %[source]\n\tfstps %[output]"
        : [output] "=m"(*output) : [source] "m"(source) : "st", "memory");
}
} // namespace

long double CameraCutTrack::Progress() const {
    float done;
    long double fallback;
    asm volatile("flds %[zero]\n\tfsts %[done]"
        : "=t"(fallback), [done] "=m"(done)
        : [zero] "m"(Global<float>(NFS_AT(sharedFloatZero))) : "memory");
    CameraCutClock* const timing = clock;
    if (timing == nullptr) return fallback;
    const unsigned kind = timing->kind;
    if (kind == 0) {
        void* const world = Global<void*>(::nfs::sim::CinematicDirectorAddress());
        return world != nullptr ? MeasurePlayerDistance(world, fallback, done) : fallback;
    }
    if (kind <= 3) return MeasureClockProgress(this, kind, fallback);
    return fallback;
}
CameraCutRecord* CameraCutTrack::RecordAt(int index) const {
    return reinterpret_cast<CameraCutRecord*>(reinterpret_cast<unsigned>(this)
        + 0x28u + static_cast<unsigned>(index) * 0x84u);
}
int CameraCutTrack::FindSegment(const volatile float& value) const {
    int index = static_cast<int>(count) - 1;
    while (index > 0) {
        if (KeyAtOrBelow(RecordAt(index)->key, value)) return index;
        --index;
    }
    return index;
}
void CameraCutTrack::PublishKey(int index, float* output) const {
    if (index < 0) PublishFloat(output, Global<float>(NFS_AT(sharedFloatZero)));
    else if (index >= count) PublishFloat(output, Global<float>(NFS_AT(sharedUnitAndBaseInterface)));
    else PublishFloat(output, RecordAt(index)->key);
}
CameraCutRecord* CameraCutTrack::SampleSpan(const volatile CameraSpanOutputs& outputs) {
    float rounded;
    if (!RoundIntoUnitRange(Progress(), rounded)) return nullptr;
    const int found = FindSegment(rounded);
    float* const place = outputs.place;
    if (place != nullptr)
        *reinterpret_cast<volatile RawWord*>(place) = __builtin_bit_cast(unsigned, rounded);
    float* const key = outputs.key;
    if (key != nullptr) PublishKey(found, key);
    float* const next = outputs.next;
    if (next != nullptr) PublishKey(found + 1, next);
    const int last = static_cast<int>(count) - 1;
    const int lower = found > 0 ? found : 0;
    if (found != (last >= lower ? lower : last)) return nullptr;
    return RecordAt(found);
}
__attribute__((noipa)) CameraCutRecord* CameraCutTrack::SampleArguments(
    CameraCutTrack* track, const volatile CameraSpanOutputs& outputs) {
    return track->SampleSpan(outputs);
}
__attribute__((noipa)) int CameraCutTrack::FindSegmentArguments(
    const CameraCutTrack* track, const volatile float& value) {
    return track->FindSegment(value);
}
__attribute__((naked, noipa)) int NFS_THISCALL LastEntryAtOrBelow_46d2e0(void*, float) {
    // Read the caller's original float word only when a comparison is needed.
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %c[body]\n\taddl $8,%%esp\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        : : [body] "i"(&CameraCutTrack::FindSegmentArguments) : "memory");
}
__attribute__((naked, noipa)) void* NFS_THISCALL FindSpanAt_47b150(
    void*, float*, float*, float*) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %c[body]\n\taddl $8,%%esp\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $12"
        : : [body] "i"(&CameraCutTrack::SampleArguments) : "memory");
}
} // namespace nfs::camera
namespace nfs::world {
long double NFS_THISCALL Progress_47b030(void* track) {
    return static_cast<camera::CameraCutTrack*>(track)->Progress();
}
} // namespace nfs::world

NFS_BIND_CODE(0x0047b030, nfs::world::Progress_47b030);
NFS_DIAGNOSTIC_CODE(0x0047b030, nfs::world::Progress_47b030);
NFS_BIND_CODE(0x0046d2e0, nfs::camera::LastEntryAtOrBelow_46d2e0);
NFS_DIAGNOSTIC_CODE(0x0046d2e0, nfs::camera::LastEntryAtOrBelow_46d2e0);
NFS_BIND_CODE(0x0047b150, nfs::camera::FindSpanAt_47b150);
NFS_DIAGNOSTIC_CODE(0x0047b150, nfs::camera::FindSpanAt_47b150);

#endif
