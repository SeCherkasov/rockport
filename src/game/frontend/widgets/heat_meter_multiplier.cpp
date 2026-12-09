#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/original_data/split_record_addresses.h"
#include "game/frontend/widgets/heatmeter.h"
#include "game/math/scalar/integer_conversion_x87.h"

#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool Matches_514da0(const void*, const void*);
void SelectEntryByKey(void*, const void*, char);
void SetField8c_514fb0(void*, unsigned);
void MarkSubtree(void*);
void ClearSubtree(void*);
int Printf_5252d0(void*, unsigned, const char*, ...);

namespace {
const volatile unsigned& Word(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}

struct MultiplierFrame {
    volatile unsigned fraction;
    volatile unsigned multiplier;
};
static_assert(sizeof(MultiplierFrame) == 8);

// Keep physical EAX from the existing cdecl providers without assigning an
// unsigned return type to their void/bool declarations. All packets are DWORDs.
__attribute__((naked, noipa)) unsigned CallWords(
    unsigned, const volatile unsigned*, unsigned, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "mov 16(%%ebp),%%ecx\n\tmov %%ecx,%%eax\n\tshl $2,%%eax\n\t"
        "neg %%eax\n\tand $15,%%eax\n\tsub %%eax,%%esp\n\t"
        "mov 12(%%ebp),%%edx\n\t1: test %%ecx,%%ecx\n\tjz 2f\n\t"
        "push -4(%%edx,%%ecx,4)\n\tdec %%ecx\n\tjmp 1b\n\t"
        "2: mov 20(%%ebp),%%eax\n\tcall *8(%%ebp)\n\t"
        "mov %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\tpop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\tret"
        ::: "memory");
}

// Physical ST0 input and EDX:EAX output at the existing truncation boundary.
__attribute__((naked, noipa)) unsigned TruncateStack() {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "call %P0\n\tmov %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\tret"
        :: "i"(&::nfs::math::TruncateX87ToInt64) : "memory");
}
__attribute__((naked, noipa)) unsigned TruncateWord(
    const volatile unsigned*, unsigned) {
    asm volatile(
        "mov 4(%%esp),%%edx\n\tmov 8(%%esp),%%eax\n\tflds (%%edx)\n\t"
        "jmp %P0" :: "i"(&TruncateStack) : "memory");
}

template<class Function>
unsigned Invoke1(Function* function, unsigned first, unsigned reply) {
    volatile unsigned packet[1];
    packet[0] = first;
    return CallWords(reinterpret_cast<unsigned>(function), packet, 1u, reply);
}
template<class Function>
unsigned Invoke2(Function* function, unsigned first, unsigned second,
                 unsigned reply) {
    volatile unsigned packet[2];
    packet[0] = first;
    packet[1] = second;
    return CallWords(reinterpret_cast<unsigned>(function), packet, 2u, reply);
}
template<class Function>
unsigned Invoke3(Function* function, unsigned first, unsigned second,
                 unsigned third, unsigned reply) {
    volatile unsigned packet[3];
    packet[0] = first;
    packet[1] = second;
    packet[2] = third;
    return CallWords(reinterpret_cast<unsigned>(function), packet, 3u, reply);
}

unsigned Compare(const volatile unsigned& left,
                 const volatile unsigned& right, unsigned reply) {
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                 : "+a"(reply) : "m"(left), "m"(right) : "st", "memory");
    return reply;
}
bool Greater(unsigned reply) { return ((reply >> 8) & 0x41u) == 0u; }
bool OddShareParity(unsigned reply) {
    return __builtin_parity((reply >> 8) & 5u) != 0;
}

// Each output narrows once, in the raw provider argument. Pointer lookup is
// deliberately between FLD/optional FSUB and the doubling of the bar fraction.
void BuildBar(const HeatMeter* meter, unsigned offset,
              const volatile unsigned& source, bool subtractHalf,
              unsigned& object, volatile unsigned& bits) {
    const auto& half = Word(NFS_AT(sharedGeneralHalf));
    const auto& width = Word(NFS_AT(rdata_008A04A4));
    if (subtractHalf) {
        asm volatile(
            "flds %3\n\tfsubs %4\n\tmov (%2,%5),%%edx\n\t"
            "fadd %%st(0),%%st\n\tfmuls %6\n\tfsubrs %6\n\tfstps %1"
            : "=&d"(object), "=m"(bits)
            : "r"(meter), "m"(source), "m"(half), "r"(offset), "m"(width)
            : "st", "memory");
    } else {
        asm volatile(
            "flds %3\n\tmov (%2,%4),%%edx\n\t"
            "fadd %%st(0),%%st\n\tfmuls %5\n\tfsubrs %5\n\tfstps %1"
            : "=&d"(object), "=m"(bits)
            : "r"(meter), "m"(source), "r"(offset), "m"(width)
            : "st", "memory");
    }
}

}  // namespace

unsigned HeatMeter::UpdateBarsAndCaption(HeatMeter* meter, void* storage,
                                            unsigned whole) {
    auto& frame = *static_cast<MultiplierFrame*>(storage);
    const auto* const fields = static_cast<const volatile HeatMeter*>(meter);
    const auto& zero = Word(NFS_AT(sharedFloatZero));
    const auto& half = Word(NFS_AT(sharedGeneralHalf));
    unsigned reply = whole;
    // FST retains the wide difference for the first comparison. Subsequent
    // comparisons and bar calculations reload the rounded original E-8 cell.
    asm volatile(
        "fildl %1\n\tfsubrs %2\n\tfsts %1\n\tfcomps %3\n\tfnstsw %%ax"
        : "+a"(reply), "+m"(frame.fraction)
        : "m"(frame.multiplier), "m"(half) : "st", "memory");

    unsigned object;
    volatile unsigned barWord;
    BuildBar(meter, 0x50u, Greater(reply) ? half : frame.fraction,
             false, object, barWord);
    reply = Invoke2(&SetField8c_514fb0, object, barWord, reply);

    reply = Compare(frame.fraction, half, reply);
    const bool upperStarted = Greater(reply);
    BuildBar(meter, 0x54u, upperStarted ? frame.fraction : zero,
             upperStarted, object, barWord);
    // 56673E explicitly replaces EAX with the upper-bar pointer.
    reply = Invoke2(&SetField8c_514fb0, object, barWord, object);

    reply = Compare(frame.multiplier, Word(NFS_AT(sharedUnitAndBaseInterface)), reply);
    if (((reply >> 8) & 1u) != 0u) {
        reply = Invoke1(&MarkSubtree,
                        reinterpret_cast<unsigned>(fields->multiplierCaption), reply);
    } else {
        reply = Compare(frame.fraction, half, reply);
        const bool lowerHalf = OddShareParity(reply);
        const unsigned key = lowerHalf ? 0x41e1fedcu : 0x001744b3u;
        object = reinterpret_cast<unsigned>(fields->multiplierCaption);
        reply = Invoke2(&Matches_514da0, object, key,
                        lowerHalf ? reply : object);
        if ((reply & 0xffu) == 0u) {
            object = reinterpret_cast<unsigned>(fields->multiplierCaption);
            reply = Invoke3(&SelectEntryByKey, object, key, 1u, reply);
        }
        volatile unsigned packet[4];
        packet[0] = reinterpret_cast<unsigned>(fields->packageName);
        packet[1] = 0x7f91da62u;
        packet[2] = NFS_AT(heatMultiplierLabelFormat);
        packet[3] = whole;
        reply = CallWords(reinterpret_cast<unsigned>(&Printf_5252d0), packet, 4u, reply);
        object = reinterpret_cast<unsigned>(fields->multiplierCaption);
        reply = Invoke1(&ClearSubtree, object, object);
    }
    return reply;
}

unsigned HeatMeter::UpdatePhaseCaption(HeatMeter* meter, void* storage,
                                       unsigned reply) {
    auto& frame = *static_cast<MultiplierFrame*>(storage);
    const auto* const fields = static_cast<const volatile HeatMeter*>(meter);
    unsigned key;
    bool noMultiplier = !Greater(reply);
    bool lastQuarter = false;
    if (noMultiplier) {
        key = 0x001744b3u;
    } else {
        reply = Compare(frame.fraction, Word(NFS_AT(sharedFloatThreeQuarters)), reply);
        lastQuarter = Greater(reply);
        key = lastQuarter ? 0xda600155u : 0x77031c70u;
    }
    unsigned object = reinterpret_cast<unsigned>(fields->progressCaption);
    reply = Invoke2(&Matches_514da0, object, key,
                    noMultiplier ? object : reply);
    if ((reply & 0xffu) == 0u) {
        object = reinterpret_cast<unsigned>(fields->progressCaption);
        reply = Invoke3(&SelectEntryByKey, object, key, 1u,
                        lastQuarter ? object : reply);
    }
    return reply;
}

unsigned HeatMeter::UpdateMultiplierDisplay() {
    MultiplierFrame frame;
    const auto& zero = Word(NFS_AT(sharedFloatZero));
    unsigned reply;
    // Same ordered capture as the true entry; this API owns its two cells.
    asm volatile(
        "flds 0x3c(%2)\n\tmov 0x40(%2),%%eax\n\tfcomps %3\n\t"
        "mov %%eax,%1\n\tmovb $0,0x38(%2)\n\tfnstsw %%ax"
        : "=&a"(reply), "=m"(frame.multiplier)
        : "r"(this), "m"(zero) : "st", "memory");
    if (Greater(reply)) {
        frame.multiplier = Word(reinterpret_cast<unsigned>(this) + 0x3cu);
    }
    const unsigned whole = TruncateWord(&frame.multiplier, reply);
    frame.fraction = whole;
    reply = UpdateBarsAndCaption(this, &frame, whole);
    reply = Compare(frame.multiplier, zero, reply);
    return UpdatePhaseCaption(this, &frame, reply);
}

__attribute__((naked, noipa)) unsigned NFS_THISCALL
HeatMeter::UpdateMultiplierDisplayEntry(HeatMeter*, unsigned) {
    asm volatile(
        // Original locals E-8/E-4 and the original saved ESI/EDI cells.
        "sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "mov %%ecx,%%esi\n\t"
        // Preserve the original initial raw capture and the time PUSH EDI
        // publishes E-10: it follows the multiplier FLD and precedes truncation.
        "flds 0x3c(%%esi)\n\tmov 0x40(%%esi),%%eax\n\tfcomps %2\n\t"
        "mov %%eax,8(%%esp)\n\tmovb $0,0x38(%%esi)\n\tfnstsw %%ax\n\t"
        "test $0x41,%%ah\n\tjne 1f\n\tmov 0x3c(%%esi),%%ecx\n\t"
        "mov %%ecx,8(%%esp)\n\t1: flds 8(%%esp)\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-20\n\t"
        "call %P3\n\tmov %%eax,%%edi\n\tmov %%edi,8(%%esp)\n\t"
        "lea 8(%%esp),%%edx\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        // Native restores actual EDI after FLD and before the zero FCOMP;
        // later caption callbacks must not cause a second read of that cell.
        "flds 12(%%esp)\n\tpop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\tfcomps %2\n\tfnstsw %%ax\n\t"
        "lea 4(%%esp),%%edx\n\tsub $4,%%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P1\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: "i"(&HeatMeter::UpdateBarsAndCaption), "i"(&HeatMeter::UpdatePhaseCaption),
           "m"(Word(NFS_AT(sharedFloatZero))), "i"(&TruncateStack) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005666a0, nfs::frontend::HeatMeter::UpdateMultiplierDisplayEntry);
NFS_DIAGNOSTIC_CODE(0x005666a0, nfs::frontend::HeatMeter::UpdateMultiplierDisplayEntry);
