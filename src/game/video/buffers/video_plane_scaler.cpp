#include "game/video/decoder/vp6_decoder_routines.h"
#include "game/video/buffers/video_plane_scaler.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

namespace nfs::video {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Read(unsigned p) { return *reinterpret_cast<volatile Word*>(p); }
unsigned CallbackWord(const volatile unsigned& slot) { return slot; }
template <class Routine>
unsigned CallbackWord(Routine* const volatile& slot) {
    return reinterpret_cast<unsigned>(slot);
}
unsigned DivideSigned(unsigned numerator, unsigned denominator) {
    unsigned quotient;
    // IDIV retains its native faults and the wrapped 32-bit multiplication.
    asm volatile("cltd\n\tidivl %2" : "=a"(quotient) : "a"(numerator),
        "rm"(denominator) : "edx", "cc");
    return quotient;
}
unsigned long long Pair(unsigned low, unsigned high) {
    return static_cast<unsigned long long>(high) << 32 | low;
}
// Physical homes from EBP-28h. The context argument becomes the row callback;
// the vertical group-size word later becomes a destination-row cursor.
enum Home : unsigned {
    Groups = 0, SourceStep, TargetStep, RowCountOrNextTarget, Result,
    SourceCursor, LastFill, InnerFill, TargetRowsOrCursor, SourceRows,
    RowCallback = 12, Source, SourceStride, SourceWidth, SourceHeight,
    Target, TargetStride, TargetWidth, TargetHeight
};
void ChooseHorizontal(volatile unsigned* frame, unsigned ratio) {
    auto& routines = Vp6DecoderRoutines::Current();
    switch (ratio) {
    case 5: frame[RowCallback] = CallbackWord(routines.scaleRow1To2); break;
    case 6: frame[RowCallback] = CallbackWord(routines.scaleRow3To5); break;
    case 8: frame[RowCallback] = CallbackWord(routines.scaleRow4To5); break;
    case 10:
        frame[RowCallback] = reinterpret_cast<unsigned>(::nfs::CodeAt<unsigned()>(0x007fe8f2));
        break;
    default: frame[Result] = 0; break;
    }
}
bool ChooseVertical(volatile unsigned* frame, unsigned ratio) {
    unsigned last;
    auto& routines = Vp6DecoderRoutines::Current();
    switch (ratio) {
    case 5:
        frame[InnerFill] = CallbackWord(routines.fillMiddleRow1To2);
        last = CallbackWord(routines.copyLastRow1To2);
        frame[SourceRows] = 1;
        frame[TargetRowsOrCursor] = 2;
        break;
    case 6:
        frame[InnerFill] = CallbackWord(routines.fillInnerRows3To5);
        last = CallbackWord(routines.fillLastRow3To5);
        frame[SourceRows] = 3;
        frame[TargetRowsOrCursor] = 5;
        break;
    case 8:
        frame[InnerFill] = CallbackWord(routines.fillInnerRows4To5);
        last = CallbackWord(routines.fillLastRow4To5);
        frame[SourceRows] = 4;
        frame[TargetRowsOrCursor] = 5;
        break;
    case 10:
        last = reinterpret_cast<unsigned>(::nfs::CodeAt<unsigned()>(0x007fe912));
        frame[InnerFill] = last;
        frame[LastFill] = last;
        frame[SourceRows] = 4;
        frame[TargetRowsOrCursor] = 4;
        return true;
    default: return false;
    }
    frame[LastFill] = last;
    return true;
}
} // namespace

// No helper frame remains live during a row/fill callback. These stages use
// native volatile homes; the boundary retains source/target/stride registers.
#define SCALE_STAGE __attribute__((noipa, force_align_arg_pointer))
SCALE_STAGE unsigned VideoPlaneScaler::SelectModes(volatile unsigned* frame,
    unsigned savedEbx, unsigned savedEsi, unsigned savedEdi) {
    const unsigned context = frame[RowCallback];
    const unsigned numerator = Read(context + 0x5c);
    const unsigned denominator = Read(context + 0x58);
    const unsigned horizontal = DivideSigned(numerator * 10u, denominator);
    frame[RowCallback] = 0;
    frame[-1] = savedEbx;
    frame[-2] = savedEsi;
    const unsigned verticalNumerator = Read(context + 0x64);
    frame[-3] = savedEdi;
    const unsigned verticalDenominator = Read(context + 0x60);
    frame[Result] = 1;
    ChooseHorizontal(frame, horizontal);
    const unsigned vertical = DivideSigned(verticalNumerator * 10u, verticalDenominator);
    if (!ChooseVertical(frame, vertical)) return 0;
    return frame[Result];
}

SCALE_STAGE unsigned long long VideoPlaneScaler::PrepareGroups(volatile unsigned* frame) {
    const unsigned rows = frame[TargetRowsOrCursor];
    const unsigned height = frame[TargetHeight];
    unsigned groups;
    // TargetStride is a late read after DIV, including its native fault boundary.
    asm volatile("xorl %%edx,%%edx\n\tdivl %[rows]"
        : "=&a"(groups) : "0"(rows + height - 1u), [rows] "rm"(rows)
        : "edx", "cc", "memory");
    const unsigned stride = frame[TargetStride];
    const unsigned remaining = groups - 1u;
    if (remaining != 0) {
        const unsigned sourceRows = frame[SourceRows];
        const unsigned sourceStride = frame[SourceStride];
        const unsigned sourceStep = sourceRows * sourceStride;
        const unsigned targetRows = frame[TargetRowsOrCursor];
        const unsigned targetStep = targetRows * stride;
        frame[SourceStep] = sourceStep;
        frame[TargetStep] = targetStep;
        frame[Groups] = remaining;
    }
    return Pair(remaining, stride);
}
SCALE_STAGE unsigned VideoPlaneScaler::BeginGroup(volatile unsigned* frame,
    unsigned source, unsigned target, unsigned stride) {
    const unsigned rows = frame[SourceRows];
    if (rows <= 1) return 0;
    frame[SourceCursor] = frame[SourceStride] + source;
    frame[TargetRowsOrCursor] = target + stride;
    frame[RowCountOrNextTarget] = rows - 1u;
    return 1;
}
SCALE_STAGE unsigned VideoPlaneScaler::AdvanceGroupRow(volatile unsigned* frame, unsigned stride) {
    const unsigned sourceStride = frame[SourceStride];
    frame[TargetRowsOrCursor] = frame[TargetRowsOrCursor] + stride;
    frame[SourceCursor] = frame[SourceCursor] + sourceStride;
    const unsigned count = frame[RowCountOrNextTarget] - 1u;
    frame[RowCountOrNextTarget] = count;
    return count;
}
SCALE_STAGE unsigned long long VideoPlaneScaler::NextGroup(volatile unsigned* frame,
    unsigned source, unsigned target) {
    const unsigned targetStep = frame[TargetStep];
    const unsigned sourceStep = frame[SourceStep];
    return Pair(target + targetStep, source + sourceStep);
}
SCALE_STAGE unsigned VideoPlaneScaler::FinishGroup(volatile unsigned* frame) {
    const unsigned count = frame[Groups] - 1u;
    frame[Groups] = count;
    return count;
}
SCALE_STAGE unsigned long long VideoPlaneScaler::BeginLastGroup(volatile unsigned* frame,
    unsigned source, unsigned target, unsigned stride) {
    const unsigned rows = frame[SourceRows];
    if (rows <= 1) return 0;
    const unsigned sourceStride = frame[SourceStride];
    source += sourceStride;
    frame[SourceCursor] = source;
    frame[Groups] = rows - 1u;
    return Pair(target + stride, 1);
}
SCALE_STAGE unsigned VideoPlaneScaler::AdvanceLastRow(volatile unsigned* frame) {
    const unsigned stride = frame[SourceStride];
    frame[SourceCursor] = frame[SourceCursor] + stride;
    const unsigned count = frame[Groups] - 1u;
    frame[Groups] = count;
    return count;
}
#undef SCALE_STAGE

// Stages run below the callback packet and fully return before it is used.
// Row calls borrow EBP-44h..-38h; the inner fill borrows EBP-50h..-48h while
// that row packet is still present. Last-fill packet starts at EBP-40h.
#define STAGE_FRAME "lea -40(%%ebp),%%eax\n\tsub $112,%%esp\n\t"
#define NATIVE_STACK "lea -52(%%ebp),%%esp\n\t"
__attribute__((naked, noipa))
unsigned VideoPlaneScaler::Scale(void*, const unsigned char*, unsigned, unsigned,
    unsigned, unsigned char*, unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tsub $52,%%esp\n\t"
        STAGE_FRAME "push %%edi\n\tpush %%esi\n\tpush %%ebx\n\tpush %%eax\n\t"
        "call %P[select]\n\t" NATIVE_STACK
        ".cfi_offset 3,-52\n\t.cfi_offset 6,-56\n\t.cfi_offset 7,-60\n\ttest %%eax,%%eax\n\tjz 9f\n\t"
        "mov $1,%%ebx\n\tpush 36(%%ebp)\n\tmov 28(%%ebp),%%esi\n\tmov 12(%%ebp),%%edi\n\t"
        "push %%esi\n\tpush 20(%%ebp)\n\tpush %%edi\n\tcall *8(%%ebp)\n\tadd $16,%%esp\n\t"
        STAGE_FRAME "push %%eax\n\tcall %P[prepare]\n\t" NATIVE_STACK
        "mov %%edx,%%ebx\n\ttest %%eax,%%eax\n\tjz 6f\n\t"
        "1:\n\t" STAGE_FRAME "push %%ebx\n\tpush %%esi\n\tpush %%edi\n\tpush %%eax\n\t"
        "call %P[begin]\n\t" NATIVE_STACK "test %%eax,%%eax\n\tjz 3f\n\t"
        "2:\n\tpush 36(%%ebp)\n\tpush -8(%%ebp)\n\tpush 20(%%ebp)\n\tpush -20(%%ebp)\n\t"
        "call *8(%%ebp)\n\tadd $16,%%esp\n\t"
        STAGE_FRAME "push %%ebx\n\tpush %%eax\n\tcall %P[advance]\n\t" NATIVE_STACK
        "test %%eax,%%eax\n\tjnz 2b\n\t"
        "3:\n\t" STAGE_FRAME "push %%esi\n\tpush %%edi\n\tpush %%eax\n\t"
        "call %P[next]\n\t" NATIVE_STACK "mov %%edx,%%edi\n\t"
        "push 36(%%ebp)\n\tpush %%eax\n\tpush 20(%%ebp)\n\tpush %%edi\n\t"
        "mov %%eax,-28(%%ebp)\n\tcall *8(%%ebp)\n\t"
        "push 36(%%ebp)\n\tpush %%ebx\n\tpush %%esi\n\tcall *-12(%%ebp)\n\t"
        "mov -28(%%ebp),%%esi\n\tadd $28,%%esp\n\t"
        STAGE_FRAME "push %%eax\n\tcall %P[finish]\n\t" NATIVE_STACK
        "test %%eax,%%eax\n\tjnz 1b\n\t"
        "6:\n\t" STAGE_FRAME "push %%ebx\n\tpush %%esi\n\tpush %%edi\n\tpush %%eax\n\t"
        "call %P[last]\n\t" NATIVE_STACK "test %%edx,%%edx\n\tjz 8f\n\tmov %%eax,%%edi\n\t"
        "7:\n\tpush 36(%%ebp)\n\tpush %%edi\n\tpush 20(%%ebp)\n\tpush -20(%%ebp)\n\t"
        "call *8(%%ebp)\n\tadd $16,%%esp\n\t"
        STAGE_FRAME "push %%eax\n\tcall %P[advanceLast]\n\t" NATIVE_STACK
        "add %%ebx,%%edi\n\ttest %%eax,%%eax\n\tjnz 7b\n\t"
        "8:\n\tpush 36(%%ebp)\n\tpush %%ebx\n\tpush %%esi\n\tcall *-16(%%ebp)\n\t"
        "mov -24(%%ebp),%%eax\n\tadd $12,%%esp\n\t"
        "9:\n\tmov -52(%%ebp),%%edi\n\t.cfi_restore 7\n\tmov -48(%%ebp),%%esi\n\t.cfi_restore 6\n\tmov -44(%%ebp),%%ebx\n\t.cfi_restore 3\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [select] "i"(&SelectModes), [prepare] "i"(&PrepareGroups),
        [begin] "i"(&BeginGroup), [advance] "i"(&AdvanceGroupRow),
        [next] "i"(&NextGroup), [finish] "i"(&FinishGroup),
        [last] "i"(&BeginLastGroup), [advanceLast] "i"(&AdvanceLastRow) : "memory");
}
#undef STAGE_FRAME
#undef NATIVE_STACK
} // namespace nfs::video

NFS_BIND_CODE(0x007ff6f0, nfs::video::VideoPlaneScaler::Scale);
NFS_DIAGNOSTIC_CODE(0x007ff6f0, nfs::video::VideoPlaneScaler::Scale);
