#include "game/net/transport/stream_cipher_state.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
namespace {
struct EntropyPool {
    unsigned firstTick;
    unsigned tickSum;
    unsigned callCount;
    unsigned stackWordSum;
};
static_assert(sizeof(EntropyPool) == 0x10);
static_assert(offsetof(EntropyPool, tickSum) == 4);
static_assert(offsetof(EntropyPool, callCount) == 8);
static_assert(offsetof(EntropyPool, stackWordSum) == 12);
constinit EntropyPool entropyPool{};

inline volatile unsigned char& Byte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
inline volatile unsigned char& LowByte(volatile unsigned* cell) {
    return *reinterpret_cast<volatile unsigned char*>(cell);
}
}  // namespace

unsigned StreamCipherState::ScheduleBorrowed(volatile unsigned* cells) {
    int rounds = static_cast<int>(cells[3]);
    if (rounds < 1) rounds = 1;
    const unsigned state = cells[0];
    Byte(state + 0x100u) = 0;
    Byte(state + 0x101u) = 0;
    for (unsigned index = 0; index < 0x100u; ++index)
        Byte(state + index) = static_cast<unsigned char>(index);
    const int length = static_cast<int>(cells[2]);
    if (length <= 0) return 0x100;
    const unsigned width = static_cast<unsigned>(length);
    unsigned char mixed = 0;
    const unsigned key = cells[1];
    // Native uses S12 as the round counter and the low byte of S16 as held data.
    cells[2] = static_cast<unsigned>(rounds);
    unsigned index;
    unsigned remaining;
    do {
        index = 0;
        cells[0] = index;
        unsigned cursor = state;
        do {
            for (unsigned lane = 0; lane < 4; ++lane) {
                const unsigned char held = Byte(cursor + lane);
                LowByte(cells + 3) = held;
                const unsigned position = lane == 0 ? index : cursor - state + lane;
                const unsigned char keyed = Byte(key + position % width);
                mixed = static_cast<unsigned char>(mixed + keyed + held);
                const unsigned target = state + mixed;
                const unsigned char other = Byte(target);
                Byte(cursor + lane) = other;
                // This is a fresh read after the first store, including when cells alias the box.
                const unsigned char saved = LowByte(cells + 3);
                Byte(target) = saved;
            }
            cursor += 4;
            index = cells[0] + 4u;
            cells[0] = index;
        } while (index < 0x100u);
        remaining = cells[2] - 1u;
        cells[2] = remaining;
    } while (remaining != 0);
    return index;
}

unsigned StreamCipherState::TransformBorrowed(volatile unsigned* cells) {
    const unsigned state = cells[0];
    unsigned second = Byte(state + 0x101u);
    unsigned first = Byte(state + 0x100u);
    int remaining = static_cast<int>(cells[2]);
    const bool positive = remaining > 0;
    // Native S-4 is writable scratch, not a saved incoming ECX value.
    cells[-2] = second;
    if (positive) {
        unsigned data = cells[1];
        do {
            const unsigned previousSecond = cells[-2];
            first = (first + 1u) & 0xffu;
            const unsigned held = Byte(state + first);
            second = (previousSecond + held) & 0xffu;
            cells[0] = held;
            const unsigned other = Byte(state + second);
            Byte(state + first) = static_cast<unsigned char>(other);
            cells[2] = other;
            const unsigned char saved = LowByte(cells);
            Byte(state + second) = saved;
            const unsigned savedOther = cells[2];
            const unsigned char input = Byte(data);
            cells[-2] = second;
            const unsigned savedHeld = cells[0];
            const unsigned char mask = Byte(state + ((savedOther + savedHeld) & 0xffu));
            Byte(data) = static_cast<unsigned char>(input ^ mask);
            ++data;
            --remaining;
        } while (remaining != 0);
    }
    Byte(state + 0x100u) = static_cast<unsigned char>(first);
    if (positive) {
        const unsigned char finalSecond = LowByte(cells - 2);
        Byte(state + 0x101u) = finalSecond;
    } else {
        Byte(state + 0x101u) = static_cast<unsigned char>(second);
    }
    return state;
}

unsigned StreamCipherState::Schedule(void* state, const void* key, int length, int rounds) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(state), reinterpret_cast<unsigned>(key),
        static_cast<unsigned>(length), static_cast<unsigned>(rounds)};
    return ScheduleBorrowed(cells);
}
unsigned StreamCipherState::Transform(void* state, void* data, int length) {
    volatile unsigned cells[5];
    cells[2] = reinterpret_cast<unsigned>(state);
    cells[3] = reinterpret_cast<unsigned>(data);
    cells[4] = static_cast<unsigned>(length);
    return TransformBorrowed(cells + 2);
}
unsigned StreamCipherState::ScheduleNative([[maybe_unused]] void* state,
        [[maybe_unused]] const void* key, [[maybe_unused]] int length, [[maybe_unused]] int rounds) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&StreamCipherState::ScheduleBorrowed) : "memory", "cc");
}
unsigned StreamCipherState::TransformNative([[maybe_unused]] void* state,
        [[maybe_unused]] void* data, [[maybe_unused]] int length) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&StreamCipherState::TransformBorrowed) : "memory", "cc");
}
// 0x008586F0, 131 bytes. Stirs the sixteen-byte pool at 0x009C3E14 and,
// when there is a buffer, runs it over that buffer. cdecl, three words
// (buffer, length, key state), bare `ret`; neither caller (0x00858780,
// 0x00859E60) reads eax.
//
// The pool: +0x00 the first tick ever seen (0x0084BCB0, taken once while
// the word is zero), +0x04 the sum of every tick, +0x08 a call counter,
// +0x0C a sum of raw stack words. That last sum is the reason the body is
// written in assembly: the loop adds 32 words starting at its own counter
// slot (`add ecx,[esp+eax*4+4]` with the counter stored back each turn),
// so it reads the counter while still zero, the return address, the three
// arguments and whatever the caller's frame holds above them. C++ cannot
// name those words, and a different frame would stir a different pool.
//
// With a buffer (first word non-zero): 0x0085AD50(key, pool, 0x10, 3)
// mixes the pool into the key state, then 0x0085AEB0(key, buffer, length)
// runs the key over the buffer. Both cdecl, cleaned together after.
__attribute__((naked)) void StreamCipherState::StirEntropy(void* /*buffer*/, int /*length*/,
                                       void* /*key*/) {
    __asm__ __volatile__(
        "pushl %%ecx\n\t"
        "movl %c[pool], %%eax\n\t"
        "testl %%eax, %%eax\n\t"
        "jne 1f\n\t"
        "movl $" NFS_ASM_CODE(8699056) ", %%eax\n\t"  // 0x0084BCB0
        "call *%%eax\n\t"
        "movl %%eax, %c[pool]\n"
        "1:\n\t"
        "movl $" NFS_ASM_CODE(8699056) ", %%eax\n\t"  // 0x0084BCB0
        "call *%%eax\n\t"
        "movl %c[pool]+4, %%ecx\n\t"
        "addl %%eax, %%ecx\n\t"
        "incl %c[pool]+8\n\t"
        "xorl %%eax, %%eax\n\t"
        "movl %%ecx, %c[pool]+4\n\t"
        "movl %c[pool]+12, %%ecx\n\t"
        "movl %%eax, (%%esp)\n\t"
        "pushl %%edi\n"
        "2:\n\t"
        "addl 4(%%esp,%%eax,4), %%ecx\n\t"
        "incl %%eax\n\t"
        "cmpl $0x20, %%eax\n\t"
        "movl %%eax, 4(%%esp)\n\t"
        "jl 2b\n\t"
        "movl 0xc(%%esp), %%edi\n\t"
        "testl %%edi, %%edi\n\t"
        "movl %%ecx, %c[pool]+12\n\t"
        "je 3f\n\t"
        "pushl %%esi\n\t"
        "movl 0x18(%%esp), %%esi\n\t"
        "pushl $3\n\t"
        "pushl $0x10\n\t"
        "pushl $%c[pool]\n\t"
        "pushl %%esi\n\t"
        "call %P[schedule]\n\t"
        "movl 0x24(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%edi\n\t"
        "pushl %%esi\n\t"
        "call %P[transform]\n\t"
        "addl $0x1c, %%esp\n\t"
        "popl %%esi\n"
        "3:\n\t"
        "popl %%edi\n\t"
        "popl %%ecx\n\t"
        "ret"
        :: [schedule] "i" (&StreamCipherState::ScheduleNative),
           [transform] "i" (&StreamCipherState::TransformNative),
           [pool] "i" (&entropyPool)
        : "memory", "cc");
}

}  // namespace nfs::net
NFS_BIND_CODE(0x0085ad50, nfs::net::StreamCipherState::ScheduleNative);
NFS_DIAGNOSTIC_CODE(0x0085ad50, nfs::net::StreamCipherState::ScheduleNative);
NFS_BIND_CODE(0x0085aeb0, nfs::net::StreamCipherState::TransformNative);
NFS_DIAGNOSTIC_CODE(0x0085aeb0, nfs::net::StreamCipherState::TransformNative);

NFS_BIND_CODE(0x008586f0, nfs::net::StreamCipherState::StirEntropy);
NFS_DIAGNOSTIC_CODE(0x008586f0, nfs::net::StreamCipherState::StirEntropy);
