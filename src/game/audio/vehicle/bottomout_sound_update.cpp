#if defined(__x86_64__)
#include "game/audio/vehicle/bottomout_sound.h"
namespace nfs::audio { void BottomOutSound::Update(const volatile unsigned& elapsed) { UpdateBottomOutSound(*this, elapsed); } }
#else
#include "game/audio/vehicle/bottomout_sound.h"
#include "game/audio/curves/sound_curves.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
float Constant(unsigned address) { return *reinterpret_cast<volatile float*>(address); }
bool Above(const volatile float& timer, unsigned address) {
    const float value = timer;
    const float boundary = Constant(address);
    return value > boundary;
}
// 4DE709: the held outgoing level precedes clearing the source request byte.
__attribute__((naked, noinline)) void StartRequested(BottomOutSound*, void*, unsigned) {
    asm volatile("movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%edx\n\tmovl 12(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmovb $0, 0x128(%%edx)\n\t"
        "call " NFS_ASM_CODE(5104880) "\n\t.cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
// Native initializes only the marker byte. Its stale high bytes remain physical
// stack bytes, never an indeterminate C++ scalar. Land reads only its low byte.
// The final FSTP32 writes the actual outgoing strength after both pushes.
__attribute__((naked, noinline)) void ReportLanding(BottomOutSound*, const long double*, unsigned) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\tmovl 12(%%esp), %%ecx\n\t"
        "subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\tmovb %%cl, (%%esp)\n\t"
        "pushl (%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "fldt (%%edx)\n\tfstps (%%esp)\n\tmovl %%eax, %%ecx\n\t"
        "call " NFS_ASM_CODE(5104496) "\n\t.cfi_adjust_cfa_offset -8\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
void AdvanceTimer(volatile float& timer, volatile unsigned char& flag,
                  const volatile BottomOutWord& elapsedCell) {
    asm volatile("flds %2\n\tmovb $0, %1\n\tfadds %0\n\tfstps %0"
        : "+m"(timer), "=m"(flag) : "m"(elapsedCell) : "st", "memory");
}
}
void BottomOutSound::Update(const volatile BottomOutWord& elapsedCell) {
    auto* const fields = static_cast<volatile BottomOutSound*>(this);
    void* const record = Field<void*>(fields->vehicle, 0x34);
    if (record == nullptr) return;
    const bool firstOccupied = Field<void*>(record, 0xcc) != nullptr;
    bool pairAB = false, pairBC = false, pairCD = false, pairDA = false;
    // Keep the native shared-test chain, including the held first occupancy.
    if (firstOccupied) {
        if (Field<void*>(record, 0x110) == nullptr) goto testCD;
        pairAB = true;
    }
    if (Field<void*>(record, 0x110) != nullptr) {
        if (Field<void*>(record, 0x154) == nullptr) goto testDA;
        pairBC = true;
    }
 testCD:
    if (Field<void*>(record, 0x154) != nullptr) {
        if (Field<void*>(record, 0x198) == nullptr) goto pairsReady;
        pairCD = true;
    }
 testDA:
    if (Field<void*>(record, 0x198) != nullptr && firstOccupied) pairDA = true;
 pairsReady:
    if (Field<void*>(record, 0x228) == nullptr) {
        void* const source = fields->source;
        if (Field<unsigned char>(source, 0x128) != 0) {
            const unsigned held = Field<unsigned>(source, 0x12c);
            StartRequested(this, source, held);
        }
    }
    if (fields->latch == 0) {
        void* const now = Field<void*>(fields->vehicle, 0x34);
        const long double first = Field<float>(now, 0x34);
        const long double sum = first + Field<float>(now, 0x30);
        const long double product = sum * Constant(NFS_AT(sharedFloatZero));
        const long double spread = product + Field<float>(now, 0x38);
        if (spread < static_cast<long double>(Constant(NFS_AT(data_008EFC5C)))) {
            const int occupied = static_cast<VehicleSoundState*>(now)->WheelsOnGround();
            if (static_cast<long double>(occupied) < Constant(NFS_AT(sharedUnitAndBaseInterface)))
                fields->latch = 1;
        }
    }
    void* const node = Field<void*>(fields->vehicle, 0x34);
    const bool leading = Field<void*>(node, 0xcc) != nullptr &&
        Field<void*>(node, 0x110) != nullptr &&
        Above(fields->timerAB, NFS_AT(rdata_00897E1C)) && fields->flagAB == 0;
    const bool trailing = Field<void*>(node, 0x154) != nullptr &&
        Field<void*>(node, 0x198) != nullptr &&
        Above(fields->timerCD, NFS_AT(rdata_00897E1C)) && fields->flagCD == 0;
    bool wanted = false;
    unsigned marker = 0;
    if (leading || (trailing && fields->latch == 0)) {
        wanted = true;
        if (leading && Above(fields->timerAB, NFS_AT(rdata_00897E1C, 4))) marker = 1;
        else if (trailing && Above(fields->timerCD, NFS_AT(rdata_00897E1C, 4))) marker = 1;
    }
    bool report = wanted;
    if (fields->latch != 0) {
        if ((pairAB && fields->flagAB == 0) || (pairCD && fields->flagCD == 0) ||
            (pairBC && fields->flagBC == 0) || (pairDA && fields->flagDA == 0)) {
            marker = 1;
            report = true;
        }
    }
    if (report) {
        long double strength;
        if (Field<void*>(node, 0x228) == nullptr) {
            volatile float accumulator = 0.0f;
            for (unsigned left = 4; left != 0; --left) {
                void* const current = Field<void*>(fields->vehicle, 0x34);
                const long double first = Field<float>(current, leading ? 0x108 : 0x190);
                const long double sum = first + Field<float>(current, leading ? 0xc4 : 0x14c);
                volatile float asked = static_cast<float>(sum);
                const long double sample = sound_curves::BottomOut().Sample(
                    __builtin_bit_cast(unsigned, static_cast<float>(asked)));
                accumulator = static_cast<float>(sample + static_cast<long double>(accumulator));
            }
            strength = static_cast<long double>(accumulator) * Constant(NFS_AT(rdata_00898858));
        } else strength = 127.0L;
        ReportLanding(this, &strength, marker);
    }
    void* const holder = fields->vehicle;
    void* const tail = Field<void*>(holder, 0x34);
    int occupied = Field<void*>(tail, 0xcc) != nullptr ? 1 : 0;
    if (Field<void*>(tail, 0x110) != nullptr) ++occupied;
    if (Field<void*>(tail, 0x154) != nullptr) ++occupied;
    if (Field<void*>(tail, 0x198) != nullptr) ++occupied;
    if (static_cast<long double>(occupied) == Constant(NFS_AT(sharedUnitAndBaseInterface)) && fields->latch != 0)
        fields->latch = 0;
    void* current = Field<void*>(holder, 0x34);
    if (Field<void*>(current, 0xcc) != nullptr && Field<void*>(current, 0x110) != nullptr) {
        fields->flagAB = 1;
        Field<unsigned>(this, 0x4c) = 0;
    } else AdvanceTimer(fields->timerAB, fields->flagAB, elapsedCell);
    current = Field<void*>(holder, 0x34);
    if (Field<void*>(current, 0x154) != nullptr && Field<void*>(current, 0x198) != nullptr) {
        fields->flagCD = 1;
        Field<unsigned>(this, 0x54) = 0;
    } else AdvanceTimer(fields->timerCD, fields->flagCD, elapsedCell);
    current = Field<void*>(holder, 0x34);
    if (Field<void*>(current, 0x110) != nullptr && Field<void*>(current, 0x154) != nullptr) {
        fields->flagBC = 1;
        Field<unsigned>(this, 0x5c) = 0;
    } else AdvanceTimer(fields->timerBC, fields->flagBC, elapsedCell);
    current = Field<void*>(holder, 0x34);
    if (Field<void*>(current, 0xcc) != nullptr && Field<void*>(current, 0x198) != nullptr) {
        fields->flagDA = 1;
        Field<unsigned>(this, 0x64) = 0;
    } else AdvanceTimer(fields->timerDA, fields->flagDA, elapsedCell);
}
}  // namespace nfs::audio

#endif
