#if !defined(__x86_64__)
#include "game/audio/mixer/resampler_stage.h"

namespace nfs::audio {
namespace {
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned Word(unsigned address) { return *reinterpret_cast<volatile const unsigned*>(address); }
void Store(unsigned address, unsigned value) { *reinterpret_cast<volatile unsigned*>(address) = value; }

__attribute__((noipa, optimize("no-omit-frame-pointer")))
int PullUnity(ResamplerState* state, void* source, unsigned want,
              unsigned first, unsigned second) {
    int answer;
    asm volatile("mov %[state],%%edx\n\tmovzbl 0x1a(%%edx),%%ecx\n\t"
                 "mov %[source],%%eax\n\tpush %%ecx\n\tpush %[second]\n\t"
                 "push %[first]\n\tpush %[want]\n\tpush %%eax\n\t"
                 "call *(%%eax)\n\tadd $20,%%esp"
                 : "=a"(answer)
                 : [state] "m"(state), [source] "m"(source), [want] "m"(want),
                   [first] "m"(first), [second] "m"(second)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
int PullScaled(ResamplerState* state, void* source, unsigned want,
               unsigned first, volatile unsigned* incoming) {
    int answer;
    // The original second-buffer cell is read after flag/first are pending.
    asm volatile("mov %[state],%%edx\n\tmovzbl 0x1a(%%edx),%%ecx\n\t"
                 "mov %[source],%%eax\n\tpush %%ecx\n\tpush %[first]\n\t"
                 "mov %[incoming],%%edx\n\tpush 12(%%edx)\n\tpush %[want]\n\t"
                 "push %%eax\n\tcall *(%%eax)\n\tadd $20,%%esp"
                 : "=a"(answer)
                 : [state] "m"(state), [source] "m"(source), [want] "m"(want),
                   [first] "m"(first), [incoming] "m"(incoming)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned Resample(ResamplerState* state, unsigned first, volatile unsigned* incoming,
                  unsigned* fraction, int* historyLength) {
    unsigned position;
    int length;
    // Whole position is the true first formal, zeroed with five words pending.
    // Rate/fraction/output are captured at their native publication boundaries.
    asm volatile("mov %[state],%%esi\n\tmov %[incoming],%%edx\n\t"
                 "mov 0x20(%%esi),%%eax\n\tshl $16,%%eax\n\t"
                 "mov %[fraction],%%ecx\n\tmov %%eax,(%%ecx)\n\t"
                 "mov 0x1c(%%esi),%%eax\n\tmov %%eax,%%ecx\n\tshl $16,%%ecx\n\t"
                 "push %%ecx\n\tshr $16,%%eax\n\tpush %%eax\n\tpush %[fraction]\n\t"
                 "push %%edx\n\tpush 12(%%edx)\n\tmovl $0,(%%edx)\n\t"
                 "push %[first]\n\tpush 4(%%edx)\n\tcall *0x24(%%esi)\n\t"
                 "mov %[incoming],%%edx\n\tmov (%%edx),%%eax\n\tshl $16,%%eax\n\t"
                 "mov %[fraction],%%ecx\n\tmov (%%ecx),%%ecx\n\tshr $16,%%ecx\n\t"
                 "or %%ecx,%%eax\n\tmovswl 0x2a(%%esi),%%edx\n\t"
                 "mov %%eax,0x20(%%esi)\n\tadd $28,%%esp"
                 : "=a"(position), "=d"(length)
                 : [state] "m"(state), [first] "m"(first),
                     [incoming] "m"(incoming), [fraction] "m"(fraction)
                 : "ecx", "esi", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    *historyLength = length;
    return position;
}

void KeepHistory(volatile ResamplerState* state, unsigned from, bool clearPositionHigh) {
    for (unsigned index = 0; index != 3; ++index)
        state->history[index] = Word(from + index * 4u);
    const unsigned last = Word(from + 12u);
    if (clearPositionHigh)
        *reinterpret_cast<volatile unsigned short*>(reinterpret_cast<unsigned>(state) + 0x22u) = 0;
    state->history[3] = last;
}
int ClearHistory(volatile ResamplerState* state, int answer) {
    if (state->primed == 0) state->primed = 1;
    for (unsigned index = 0; index != 4; ++index) state->history[index] = 0;
    return answer;
}

int PassThrough(ResamplerState* state, unsigned count, unsigned first,
                unsigned second, volatile unsigned* incoming) {
    auto& node = *static_cast<volatile ResamplerState*>(state);
    unsigned want = count;
    const bool primed = node.primed != 0;
    const int history = node.historyLength;
    if (!primed) {
        want = count - static_cast<unsigned>(history) + 4u;
    } else {
        incoming[3] = 0;
        unsigned bound = 4u - static_cast<unsigned>(history);
        if (Signed(bound) > 0) {
            do {
                const unsigned index = static_cast<unsigned>(static_cast<int>(node.historyLength)) + incoming[3];
                const long double sample = *reinterpret_cast<volatile const float*>(
                    reinterpret_cast<unsigned>(state) + 0x2cu + index * 4u);
                *reinterpret_cast<volatile float*>(second) = static_cast<float>(sample);
                const int length = node.historyLength;
                second += 4u;
                incoming[3] = incoming[3] + 1u;
                bound = 4u - static_cast<unsigned>(length);
            } while (Signed(incoming[3]) < Signed(bound));
        }
    }
    void* const source = node.source;
    if (source != nullptr)
        incoming[2] = static_cast<unsigned>(PullUnity(state, source, want, first, second));
    const int answer = Signed(incoming[2]);
    if (answer <= 0) return ClearHistory(&node, answer);
    unsigned from;
    if (node.primed == 0) {
        const int length = node.historyLength;
        const unsigned currentCount = incoming[1];
        node.primed = 1;
        from = second + (currentCount - static_cast<unsigned>(length)) * 4u;
    } else {
        from = second + incoming[1] * 4u - 16u;
    }
    KeepHistory(&node, from, false);
    return Signed(incoming[1]);
}

int Convert(ResamplerState* state, unsigned count, unsigned rate,
            unsigned first, volatile unsigned* incoming) {
    auto& node = *static_cast<volatile ResamplerState*>(state);
    unsigned want = (rate * count + node.position) >> 16;
    if (node.primed == 0) {
        const int length = node.historyLength;
        want += 4u - static_cast<unsigned>(length);
        if (length > 0) {
            unsigned index = 0;
            int bound;
            do {
                *reinterpret_cast<volatile float*>(first) = 0.0f;
                bound = node.historyLength;
                first += 4u;
                ++index;
            } while (Signed(index) < bound);
        }
    } else {
        for (unsigned index = 0; index != 4; ++index)
            Store(first + index * 4u, node.history[index]);
        first += 16u;
    }
    if (Signed(want) > 0) {
        void* const source = node.source;
        if (source != nullptr) {
            const int answer = PullScaled(state, source, want, first, incoming);
            if (answer <= 0) return ClearHistory(&node, answer);
        }
    }
    if (node.primed != 0)
        first += static_cast<unsigned>(static_cast<int>(node.historyLength)) * 4u - 16u;
    else
        node.primed = 1;
    unsigned fraction;
    int length;
    const unsigned position = Resample(state, first, incoming, &fraction, &length);
    const unsigned from = first + ((position >> 16) - static_cast<unsigned>(length)) * 4u;
    KeepHistory(&node, from, true);
    return Signed(incoming[1]);
}
} // namespace

int ResamplerStage::PullIncoming(volatile unsigned* incoming) {
    const unsigned count = incoming[1];
    const unsigned second = incoming[3];
    auto* const state = reinterpret_cast<ResamplerState*>(incoming[0]);
    const unsigned rate = static_cast<volatile ResamplerState*>(state)->rate;
    const unsigned first = incoming[2];
    // Native reuses the first-buffer argument as its pulled-answer cell.
    incoming[2] = count;
    if (rate == 0x10000u) return PassThrough(state, count, first, second, incoming);
    return Convert(state, count, rate, first, incoming);
}
} // namespace nfs::audio

#endif
