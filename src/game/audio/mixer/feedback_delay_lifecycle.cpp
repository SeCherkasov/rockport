#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/mixer/prime_delay_length.h"
#include "game/audio/mixer/feedback_delay_line.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void ZeroFill_822050(void* block, int bytes);

unsigned FeedbackDelayLine::Construct(FeedbackDelayState* state) {
    // The callback words are published after the common node header, and the
    // owned allocation before the aligned sample pointer, as at 8249DF.
    volatile FeedbackDelayState& node = *state;
    node.source = nullptr;
    node.unk_0c = 0;
    node.unk_10 = 0;
    node.unk_14 = 0;
    node.active = 0;
    node.releaseEntry = reinterpret_cast<unsigned>(&Release);
    node.feedEntry = reinterpret_cast<unsigned>(&Feed);
    node.allocation = nullptr;
    node.samples = nullptr;
    return 0;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* FeedbackDelayLine::Release(FeedbackDelayState* state) {
    void* const block = static_cast<volatile FeedbackDelayState*>(state)->allocation;
    if (block == nullptr) return nullptr;
    void* answer;
    // Release's one outgoing word remains pending while the two owned fields
    // are cleared. EBP anchors operands and the CFA through the callback.
    asm volatile("mov %[state],%%esi\n\tpush %[block]\n\t"
                 "call %P[release]\n\tmovl $0,0x20(%%esi)\n\t"
                 "movl $0,0x1c(%%esi)\n\tadd $4,%%esp"
                 : "=a"(answer)
                 : [state] "m"(state), [block] "m"(block),
                   [release] "i"(&AudioRecordArena::ReleaseBlock)
                 : "ecx", "edx", "esi", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

namespace {
// One native chain owns six pending words: Release1, Length2, Allocate1,
// Clear2. Gain retains its wide product between FST32 and FCHS/FSTP32.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ConfigureStorage(FeedbackDelayState* state, int first, int second,
                      int half, volatile unsigned* parameterCell) {
    asm volatile("mov %[state],%%esi\n\tmov %[first],%%edi\n\t"
                 "mov %[second],%%ebx\n\tmov %[half],%%ecx\n\t"
                 "mov %[cell],%%edx\n\tpush %%esi\n\tmov %%ecx,(%%edx)\n\t"
                 "sar $8,%%edi\n\tsar $8,%%ebx\n\tcall %P[release]\n\t"
                 "mov %[cell],%%edx\n\tfildl (%%edx)\n\tpush %%ebx\n\t"
                 "push %%edi\n\tfmuls %[scale]\n\tfsts 0x2c(%%esi)\n\t"
                 "fchs\n\tfstps 0x30(%%esi)\n\tcall %P[length]\n\t"
                 "mov %%eax,%%edi\n\tmov %%eax,0x28(%%esi)\n\tshl $2,%%edi\n\t"
                 "lea 0x10(%%edi),%%eax\n\tpush %%eax\n\tcall %P[allocate]\n\t"
                 "mov %%eax,0x20(%%esi)\n\tadd $15,%%eax\n\tshr $4,%%eax\n\t"
                 "shl $4,%%eax\n\tpush %%edi\n\tpush %%eax\n\t"
                 "mov %%eax,0x1c(%%esi)\n\tcall %P[clear]\n\t"
                 "add $24,%%esp\n\tmovl $0,0x24(%%esi)"
                 : : [state] "m"(state), [first] "m"(first),
                     [second] "m"(second), [half] "m"(half),
                     [cell] "m"(parameterCell),
                     [scale] "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloatOneOver127))),
                     [release] "i"(&FeedbackDelayLine::Release),
                     [length] "i"(&PrimeDelayLength::Aligned),
                     [allocate] "i"(&AudioRecordArena::Allocate),
                     [clear] "i"(&ZeroFill_822050)
                 : "eax", "ebx", "ecx", "edx", "esi", "edi", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
} // namespace

void FeedbackDelayLine::ConfigureIncoming(volatile unsigned* incoming) {
    const volatile unsigned* parameters =
        reinterpret_cast<const volatile unsigned*>(incoming[1]);
    const int half = __builtin_bit_cast(int, parameters[0]) >> 1;
    const int second = __builtin_bit_cast(int, parameters[2]);
    auto* const state = reinterpret_cast<FeedbackDelayState*>(incoming[0]);
    const int first = __builtin_bit_cast(int, parameters[1]);
    ConfigureStorage(state, first, second, half, incoming + 1);
}

__attribute__((naked))
void FeedbackDelayLine::Configure(FeedbackDelayState*, const unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ConfigureIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008249c2, nfs::audio::FeedbackDelayLine::Release);
NFS_DIAGNOSTIC_CODE(0x008249c2, nfs::audio::FeedbackDelayLine::Release);
NFS_BIND_CODE(0x008249df, nfs::audio::FeedbackDelayLine::Construct);
NFS_DIAGNOSTIC_CODE(0x008249df, nfs::audio::FeedbackDelayLine::Construct);
NFS_BIND_CODE(0x00824a0a, nfs::audio::FeedbackDelayLine::Configure);
NFS_DIAGNOSTIC_CODE(0x00824a0a, nfs::audio::FeedbackDelayLine::Configure);

#endif
