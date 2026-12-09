#if defined(__x86_64__)
#include "game/audio/vehicle/carsfx_trafficwoosh.h"
namespace nfs::audio { math::Calculation TrafficWooshSound::RelativeSpeed() { return TrafficWooshRelativeSpeed(*this); } void TrafficWooshSound::TryStart() { TryStartTrafficWoosh(*this); } void TrafficWooshSound::Update() { UpdateTrafficWoosh(*this); } }
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/vehicle/carsfx_trafficwoosh.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* FindNearbyEntry(const float*, float);
}
namespace nfs::sweep24 {
void DescribeCode_4dd540(int, int*, int*, int*);
}
namespace nfs::audio {
unsigned char g_EAXIsPaused();
long double NFS_THISCALL Distance_4de250(void*);
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = Field<void*>(object);
    return Field<Fn*>(table, offset);
}
// 4E7215..7229: the binary32 copy must leave the original wide answer live.
__attribute__((naked, noinline)) unsigned SampleSpeed(TrafficWooshSound*, volatile float*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\tmovl 8(%%esp), %%ecx\n\tmovl 12(%%esp), %%ebx\n\t"
        "call %P[speed]\n\tfsts (%%ebx)\n\tfcomps " NFS_ASM_AT(earlySharedFloatTen, +0x0, 0x00890bf8) "\n\t"
        "fnstsw %%ax\n\ttestb $0x41, %%ah\n\tsete %%al\n\tmovzbl %%al, %%eax\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret" : : [speed] "i"(&Distance_4de250) : "memory");
}
// 4F00BD..00C8: compare before the caller's fresh wrapper read.
__attribute__((naked, noinline)) unsigned SpeedAboveThreshold(TrafficWooshSound*) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\tcall %P[speed]\n\tfcomps " NFS_ASM_AT(earlySharedFloatTen, +0x0, 0x00890bf8) "\n\t"
        "fnstsw %%ax\n\ttestb $0x41, %%ah\n\tsete %%al\n\tmovzbl %%al, %%eax\n\tret"
        : : [speed] "i"(&Distance_4de250) : "memory");
}
// 4E7259..7292: the outer clamp's high/low words survive the inner call.
// This also retains the native FSTP32 rounding points between all three calls.
__attribute__((naked, noinline)) float SelectionVolume(float) {
    asm volatile(
        "flds 4(%%esp)\n\tfsubs " NFS_ASM_AT(earlySharedFloatTen, +0x0, 0x00890bf8) "\n\t"
        "pushl $0x3f7d70a4\n\t.cfi_adjust_cfa_offset 4\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl $0x3f800000\n\t.cfi_adjust_cfa_offset 4\n\t"
        "fmuls " NFS_ASM_AT(sharedFloat0p02, +0x0, 0x00892b64) "\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tfstps (%%esp)\n\t"
        "call " NFS_ASM_CODE(4202592) "\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tfstps (%%esp)\n\t"
        "call " NFS_ASM_CODE(4202592) "\n\tfmuls " NFS_ASM_AT(sharedSignedByteMaximum, +0x0, 0x00896ab4) "\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tpushl $0x42fe0000\n\t.cfi_adjust_cfa_offset 4\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "fstps (%%esp)\n\tcall " NFS_ASM_CODE(4202592) "\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : : "memory");
}
int SignedRemainder(int dividend, int divisor) {
    int quotient;
    int remainder;
    asm volatile("cltd\n\tidivl %3" : "=a"(quotient), "=&d"(remainder)
        : "0"(dividend), "rm"(divisor) : "cc");
    return remainder;
}
int TruncateSelection(long double value) {
    int result;
    asm volatile("fldt %1\n\tcall " NFS_ASM_TRUNCATE_X87
        : "=a"(result) : "m"(value)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
// 4E72F7..7301: index is pending before the counter increment/store.
__attribute__((naked, noinline)) void* FetchStitch(void*, int, int) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%eax\n\tmovl 12(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tincl %%edx\n\tpushl $1\n\t.cfi_adjust_cfa_offset 4\n\tmovl %%edx, " NFS_ASM_AT(bss_00914AF4, +0x0, 0x00914af4) "\n\t"
        "call " NFS_ASM_CODE(4958048) "\n\t.cfi_adjust_cfa_offset -8\n\tret" : : : "memory");
}
}
unsigned TrafficWooshSound::EffectKind() {
    auto* const fields = static_cast<volatile TrafficWooshSound*>(this);
    void* const carState = Field<void*>(fields->car, 0x34);
    auto* const instance = reinterpret_cast<void*>(reinterpret_cast<unsigned>(carState) + 0x200);
    unsigned* value = CodeAt<unsigned* NFS_THISCALL(void*, unsigned, unsigned)>(0x00454810u)(
        instance, 0x7e744600u, 0);
    if (value == nullptr) value = CodeAt<unsigned*(unsigned)>(0x006269b0u)(4);
    return *static_cast<volatile unsigned*>(value);
}
int TrafficWooshSound::HasNearby() {
    auto* const fields = static_cast<volatile TrafficWooshSound*>(this);
    void* const carState = Field<void*>(fields->car, 0x34);
    auto* const point = reinterpret_cast<const float*>(reinterpret_cast<unsigned>(carState) + 0x40);
    return math::FindNearbyEntry(point, 10.0f) != nullptr ? 1 : 0;
}
long double TrafficWooshSound::RelativeSpeed() {
    auto* const fields = static_cast<volatile TrafficWooshSound*>(this);
    void* const initial = Field<void*>(fields->car, 0x34);
    auto* const point = reinterpret_cast<const void*>(reinterpret_cast<unsigned>(initial) + 0x40);
    void* const closest = CodeAt<void*(const void*)>(0x004ba5c0u)(point);
    if (closest == nullptr) return Global<float>(NFS_AT(sharedFloatZero));
    union Component { unsigned word; float value; };
    const Component across{Field<unsigned>(closest, 0x50)};
    const Component along{Field<unsigned>(closest, 0x54)};
    void* const current = Field<void*>(fields->car, 0x34);
    const Component currentAcross{Field<unsigned>(current, 0x50)};
    const Component currentAlong{Field<unsigned>(current, 0x54)};
    volatile float acrossDelta = static_cast<long double>(across.value) - currentAcross.value;
    volatile float alongDelta = static_cast<long double>(along.value) - currentAlong.value;
    const long double alongSquare = static_cast<long double>(alongDelta) * alongDelta;
    const long double acrossSquare = static_cast<long double>(acrossDelta) * acrossDelta;
    return SquareRoot(alongSquare + acrossSquare);
}
void TrafficWooshSound::TryStart() {
    auto* const fields = static_cast<volatile TrafficWooshSound*>(this);
    void* const car = fields->car;
    if (Field<unsigned char>(car, 0x38) == 0 || fields->wrapper != nullptr) return;
    void* const state = Field<void*>(car, 0x34);
    if (Field<unsigned char>(state, 0x22c) == 0) return;
    using Near = unsigned NFS_THISCALL(void*);
    if (static_cast<unsigned char>(Slot<Near>(this, 0x34)(this)) == 0) return;
    volatile float roundedSpeed;
    if (SampleSpeed(this, &roundedSpeed) == 0) return;
    void* const clock = fields->car;
    const float now = Field<float>(clock, 0x3c);
    if (static_cast<long double>(fields->lastStart) +
        Global<float>(NFS_AT(sharedFloat3)) > static_cast<long double>(now)) return;
    volatile float volume = SelectionVolume(roundedSpeed);
    using Kind = unsigned NFS_THISCALL(void*);
    const int kind = static_cast<int>(Slot<Kind>(this, 0x38)(this));
    int start;
    int span;
    int count;
    sweep24::DescribeCode_4dd540(kind, &start, &span, &count);
    const int heldSpan = *static_cast<volatile int*>(&span);
    const int counter = Global<int>(NFS_AT(bss_00914AF4));
    const int heldCount = *static_cast<volatile int*>(&count);
    const long double scaled = static_cast<long double>(heldSpan) * volume;
    const int remainder = SignedRemainder(counter, heldCount);
    const int step = TruncateSelection(scaled * Global<float>(NFS_AT(rdata_008987A4)));
    const int first = *static_cast<volatile int*>(&start);
    void* const world = Global<void*>(NFS_AT(bss_00911FA8));
    const unsigned index = static_cast<unsigned>(remainder) -
        static_cast<unsigned>(step) * static_cast<unsigned>(heldCount) + static_cast<unsigned>(first);
    void* const playback = Field<void*>(world, 0x88);
    void* const stitch = FetchStitch(playback, static_cast<int>(index), remainder);
    PlaySelected(stitch, static_cast<int>(index));
    void* const freshCar = fields->car;
    const unsigned stamp = Field<unsigned>(freshCar, 0x3c);
    void* const levels = fields->levels;
    *reinterpret_cast<volatile unsigned*>(&fields->lastStart) = stamp;
    Field<unsigned>(levels, 0xc) = 0x7fff;
}
void TrafficWooshSound::Update() {
    auto* const fields = static_cast<volatile TrafficWooshSound*>(this);
    Field<unsigned>(fields->levels, 0xc) = 0;
    void* const held = fields->wrapper;
    if (held == nullptr) return;
    PublishParameters(held);
    const unsigned fast = SpeedAboveThreshold(this);
    void* current = fields->wrapper;
    if (fast != 0 && Field<unsigned char>(current, 0x20) != 0) {
        if (g_EAXIsPaused() == 0) return;
        current = fields->wrapper;
    }
    if (current != nullptr) {
        using Delete = void NFS_THISCALL(void*, unsigned);
        Slot<Delete>(current, 0)(current, 1);
    }
    fields->wrapper = nullptr;
}
}  // namespace nfs::audio

#endif
