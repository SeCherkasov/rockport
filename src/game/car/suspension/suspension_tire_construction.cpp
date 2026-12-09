#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/car/suspension/suspension_tire_construction.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
void* NFS_THISCALL Wheel_Wheel(void*, unsigned);

namespace {
// Read the actual incoming word after Wheel has returned, as the native heads do.
const volatile float& IncomingRadius(const volatile unsigned* words) {
    return *reinterpret_cast<const volatile float*>(words);
}
const volatile float& MinimumRadius() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloat0p1));
}
unsigned CompareRadius(const volatile unsigned* words) {
    unsigned status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                 : "=a"(status)
                 : "m"(IncomingRadius(words)), "m"(MinimumRadius())
                 : "st", "memory");
    return status;
}
long double SelectRadius(const volatile unsigned* words, unsigned status) {
    long double selected;
    const volatile float& source = (status & 0x4100u) != 0
        ? MinimumRadius() : IncomingRadius(words);
    asm volatile("flds %1" : "=t"(selected) : "m"(source) : "memory");
    return selected;
}
template<class T> T Hold(T value) {
    asm volatile("" : "+r"(value) :: "memory");
    return value;
}
void* Attribute(unsigned word) { return reinterpret_cast<void*>(word); }
}  // namespace

void SuspensionTraffic_Tire::ResetState() {
    unk_c8 = 0;
    unk_cc = 0;
    unk_d0 = 0;
    unk_d4 = 0;
    unk_d8 = 0;
    unk_dc = 0;
    unk_e0 = 0;
    unk_e4 = 0;
    unk_e8 = 0;
    unk_f0 = 0;
    unk_fc = 0;
    unk_104 = 0;
    unk_108 = 0;
}

SuspensionTraffic_Tire* SuspensionTraffic_Tire::ConstructIncoming(const volatile unsigned* words) {
    Wheel_Wheel(this, 0);
    const unsigned status = CompareRadius(words);
    const long double selectedRadius = SelectRadius(words, status);
    const int index = Hold(__builtin_bit_cast(int, words[1]));
    radius = static_cast<float>(selectedRadius);
    void* const tireHandle = Attribute(Hold(words[2]));
    void* const brakeHandle = Attribute(Hold(words[3]));
    wheelIndex = index;
    axleIndex = index >> 1;
    ResetState();
    tireAttributes = tireHandle;
    brakeAttributes = brakeHandle;
    return this;
}

__attribute__((force_align_arg_pointer)) void* SuspensionTraffic_Tire::ConstructBorrowed(SuspensionTraffic_Tire* self, const volatile unsigned* words) {
    return self->ConstructIncoming(words);
}

__attribute__((naked, noipa)) void* NFS_THISCALL SuspensionTraffic_Tire::ConstructEntry(
    void*, float, int, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&SuspensionTraffic_Tire::ConstructBorrowed) : "memory");
}

void SuspensionSimple_Tire::ResetState() {
    unk_c8 = 0;
    unk_cc = 0;
    unk_d0 = 0;
    unk_d4 = 0;
    unk_d8 = 0;
    unk_dc = 0;
    unk_e0 = 0;
    unk_e8 = 0;
    unk_ec = 0;
    unk_f4 = 0;
    unk_100 = 0;
    unk_10c = 0;
    unk_10d = 0;
    unk_110 = 0;
    unk_114 = 0;
}

SuspensionSimple_Tire* SuspensionSimple_Tire::ConstructIncoming(const volatile unsigned* words) {
    Wheel_Wheel(this, 1);
    const unsigned status = CompareRadius(words);
    const long double selectedRadius = SelectRadius(words, status);
    void* const tireHandle = Attribute(Hold(words[2]));
    radius = static_cast<float>(selectedRadius);
    const int index = Hold(__builtin_bit_cast(int, words[1]));
    tireAttributes = tireHandle;
    void* const brakeHandle = Attribute(Hold(words[3]));
    wheelIndex = index;
    brakeAttributes = brakeHandle;
    ResetState();
    unk_e4 = 0x3f800000u;
    axleIndex = index >> 1;
    unk_118 = 0.5f;
    unk_11c = 1.0f;
    return this;
}

__attribute__((force_align_arg_pointer)) void* SuspensionSimple_Tire::ConstructBorrowed(SuspensionSimple_Tire* self, const volatile unsigned* words) {
    return self->ConstructIncoming(words);
}

__attribute__((naked, noipa)) void* NFS_THISCALL SuspensionSimple_Tire::ConstructEntry(
    void*, float, int, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&SuspensionSimple_Tire::ConstructBorrowed) : "memory");
}

void SuspensionTrailer_Tire::ResetState() {
    unk_c8 = 0;
    unk_cc = 0;
    unk_d0 = 0;
    unk_d4 = 0;
    unk_d8 = 0;
    unk_dc = 0;
    unk_e0 = 0;
    unk_e4 = 0;
    unk_e8 = 0;
    unk_f0 = 0;
    unk_100 = 0;
    unk_104 = 0;
}

SuspensionTrailer_Tire* SuspensionTrailer_Tire::ConstructIncoming(const volatile unsigned* words) {
    Wheel_Wheel(this, 0);
    const unsigned status = CompareRadius(words);
    const long double selectedRadius = SelectRadius(words, status);
    const int index = Hold(__builtin_bit_cast(int, words[1]));
    radius = static_cast<float>(selectedRadius);
    void* const tireHandle = Attribute(Hold(words[2]));
    void* const brakeHandle = Attribute(Hold(words[3]));
    wheelIndex = index;
    axleIndex = index >> 1;
    ResetState();
    tireAttributes = tireHandle;
    brakeAttributes = brakeHandle;
    unk_108 = 1;
    return this;
}

__attribute__((force_align_arg_pointer)) void* SuspensionTrailer_Tire::ConstructBorrowed(SuspensionTrailer_Tire* self, const volatile unsigned* words) {
    return self->ConstructIncoming(words);
}

__attribute__((naked, noipa)) void* NFS_THISCALL SuspensionTrailer_Tire::ConstructEntry(
    void*, float, int, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&SuspensionTrailer_Tire::ConstructBorrowed) : "memory");
}

void SuspensionSpline_Tire::ResetState() {
    unk_d4 = 0;
    unk_d8 = 0;
    unk_dc = 0;
    unk_e0 = 0;
    unk_e4 = 0;
}

SuspensionSpline_Tire* SuspensionSpline_Tire::ConstructIncoming(const volatile unsigned* words) {
    Wheel_Wheel(this, 0);
    // Native publishes these two words between FCOMP and FNSTSW.
    unsigned status;
    asm volatile("flds %3\n\tfcomps %4\n\tmovb $0,%1\n\tmovl $0,%2\n\tfnstsw %%ax"
                 : "=a"(status), "=m"(unk_c4), "=m"(unk_c8)
                 : "m"(IncomingRadius(words)), "m"(MinimumRadius())
                 : "st", "memory");
    const long double selectedRadius = SelectRadius(words, status);
    unk_d0 = 0;
    radius = static_cast<float>(selectedRadius);
    ResetState();
    return this;
}

__attribute__((force_align_arg_pointer)) void* SuspensionSpline_Tire::ConstructBorrowed(SuspensionSpline_Tire* self, const volatile unsigned* words) {
    return self->ConstructIncoming(words);
}

__attribute__((naked, noipa)) void* NFS_THISCALL SuspensionSpline_Tire::ConstructEntry(
    void*, float) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SuspensionSpline_Tire::ConstructBorrowed) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068f650, nfs::car::SuspensionTraffic_Tire::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0068f650, nfs::car::SuspensionTraffic_Tire::ConstructEntry);
NFS_BIND_CODE(0x0068ff00, nfs::car::SuspensionSimple_Tire::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0068ff00, nfs::car::SuspensionSimple_Tire::ConstructEntry);
NFS_BIND_CODE(0x00690560, nfs::car::SuspensionTrailer_Tire::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x00690560, nfs::car::SuspensionTrailer_Tire::ConstructEntry);
NFS_BIND_CODE(0x00690cc0, nfs::car::SuspensionSpline_Tire::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x00690cc0, nfs::car::SuspensionSpline_Tire::ConstructEntry);
