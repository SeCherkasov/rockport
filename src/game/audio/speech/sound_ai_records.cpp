#include "game/audio/legacy/soundai.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"

namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}

namespace nfs::audio {
namespace {

constexpr unsigned kBegin = offsetof(SpeechRecordQueue, begin);
constexpr unsigned kEnd = offsetof(SpeechRecordQueue, end);

unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}
void Write(unsigned address, unsigned value) {
    *reinterpret_cast<volatile unsigned*>(address) = value;
}
unsigned CountWords(unsigned begin, unsigned end) {
    return static_cast<unsigned>(__builtin_bit_cast(int, end - begin) >> 2);
}

// The existing bool/void providers leave a physical full EAX. Only the
// specified AL test uses bool; these short boundaries retain the other bits.
static unsigned CallEmpty(unsigned target, unsigned queue, unsigned seed)
    __attribute__((naked, noipa));
static unsigned CallEmpty(unsigned, unsigned, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "mov 12(%%ebp),%%ecx\n\tmov 16(%%ebp),%%eax\n\tcall *8(%%ebp)\n\t"
        "mov %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\tret"
        ::: "memory");
}
static unsigned PushRecord(unsigned target, unsigned queue,
                           volatile unsigned* source)
    __attribute__((naked, noipa));
static unsigned PushRecord(unsigned, unsigned, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 16(%%ebp),%%eax\n\tpush %%eax\n\tmov 12(%%ebp),%%ecx\n\tcall *8(%%ebp)\n\t"
        "mov %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\tret"
        ::: "memory");
}
static unsigned DrawRecord(unsigned count) __attribute__((naked, noipa));
static unsigned DrawRecord(unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
        "mov %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\tret"
        :: "i"(&::nfs::math::RandomBelow) : "memory");
}
static void MoveRecords(unsigned first, unsigned next, unsigned bytes)
    __attribute__((naked, noipa));
static void MoveRecords(unsigned, unsigned, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push 16(%%ebp)\n\tpush 12(%%ebp)\n\tmov 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
        "mov %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\tret"
        :: "i"(&::nfs::memory::Copy) : "memory");
}

}  // namespace

// The six adjacent queues are selected by speech-kind bits, not by the
// pending-kind vector at +6C. Empty replies enter refill with their full EAX.
unsigned NFS_THISCALL SoundAI::TakeSpeechRecord(SoundAI* self, int kind) {
    unsigned queueIndex;
    unsigned ordinal;
    int last;
    switch (kind) {
    case 1:  queueIndex = 4; ordinal = 0; last = 0x200; break;
    case 2:  queueIndex = 3; ordinal = 1; last = 0x200; break;
    case 4:  queueIndex = 2; ordinal = 2; last = 0x80000; break;
    case 8:  queueIndex = 5; ordinal = 3; last = 0x200; break;
    case 16: queueIndex = 1; ordinal = 4; last = 0x10; break;
    case 32: queueIndex = 0; ordinal = 5; last = 0x20; break;
    default: return 0xffffffffu;
    }
    unsigned queue = reinterpret_cast<unsigned>(self) +
        offsetof(SoundAI, speechRecordQueues) + queueIndex * sizeof(SpeechRecordQueue);
    // Preserve the native post-callback TEST of the wrapped queue address.
    asm volatile("" : "+r"(queue) :: "memory");
    using Empty = bool NFS_THISCALL(const void*);
    const unsigned reply = CallEmpty(reinterpret_cast<unsigned>(
        ::nfs::CodeAt<Empty>(0x00702230u)), queue, ordinal);
    if ((reply & 0xffu) != 0u) {
        RefillSpeechRecordQueue(reinterpret_cast<SpeechRecordQueue*>(queue),
                                1, last, reply);
    }
    if (queue == 0u) {
        return 0xffffffffu;
    }
    const unsigned first = Read(queue + kBegin);
    const unsigned end = Read(queue + kEnd);
    const unsigned head = Read(first);
    const unsigned next = first + 4u;
    MoveRecords(first, next, (end - next) & ~3u);
    const unsigned freshEnd = Read(queue + kEnd);
    Write(queue + kEnd, freshEnd - 4u);
    return head;
}

// Ordinary calls own this packet. The native entry instead reuses original
// S4: PushRecord receives its real address, while held power and queue remain
// independent of any writes that the callback makes through that address.
unsigned SoundAI::RefillSpeechRecordQueue(SpeechRecordQueue* queue,
                                        int first, int last,
                                        unsigned incomingReply) {
    volatile unsigned packet[3] = {reinterpret_cast<unsigned>(queue),
                                   static_cast<unsigned>(first),
                                   static_cast<unsigned>(last)};
    const unsigned heldQueue = packet[0];
    const unsigned begin = Read(heldQueue + kBegin);
    unsigned reply = incomingReply;
    if (begin != 0u) {
        reply = CountWords(begin, Read(heldQueue + kEnd));
        if (reply != 0u) {
            return reply;
        }
    }
    const unsigned heldLast = packet[2];
    const unsigned power = packet[1];
    packet[0] = power;
    return FillSpeechRecordQueue(heldQueue, power, heldLast, &packet[0], reply);
}

unsigned SoundAI::FillSpeechRecordQueue(unsigned queue, unsigned power,
                                      unsigned last, volatile unsigned* source,
                                      unsigned reply) {
    using Push = void NFS_THISCALL(void*, const void*);
    while (__builtin_bit_cast(int, power) <= __builtin_bit_cast(int, last)) {
        reply = PushRecord(reinterpret_cast<unsigned>(
            ::nfs::CodeAt<Push>(0x00713670u)), queue, source);
        power += power;
        *source = power;
    }
    return ShuffleSpeechRecordQueue(queue, reply);
}

unsigned SoundAI::ShuffleSpeechRecordQueue(unsigned queue, unsigned reply) {
    for (unsigned index = 0u;; ++index) {
        const unsigned begin = Read(queue + kBegin);
        if (begin == 0u) {
            return reply;
        }
        reply = CountWords(begin, Read(queue + kEnd));
        if (index >= reply) {
            return reply;
        }
        const unsigned drawn = DrawRecord(reply);
        const unsigned heldBegin = Read(queue + kBegin);
        const unsigned here = Read(heldBegin + index * 4u);
        const unsigned drawnOffset = drawn * 4u;
        reply = Read(heldBegin + drawnOffset);
        if (reply != here) {
            Write(heldBegin + index * 4u, reply);
            const unsigned freshBegin = Read(queue + kBegin);
            reply = freshBegin + drawnOffset;
            Write(reply, here);
        }
    }
}

unsigned NFS_THISCALL SoundAI::TakeSpeechRecordEntry(SoundAI*, int) {
    asm volatile(
        "mov 4(%%esp),%%eax\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        :: "i"(&SoundAI::TakeSpeechRecord) : "memory");
}

unsigned NFS_THISCALL SoundAI::RefillSpeechRecordQueueEntry(
    SoundAI*, SpeechRecordQueue*, int, int) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov 8(%%esp),%%esi\n\tmov 4(%%esi),%%ecx\n\ttest %%ecx,%%ecx\n\tje 1f\n\t"
        "mov 8(%%esi),%%eax\n\tsub %%ecx,%%eax\n\tsar $2,%%eax\n\ttest %%eax,%%eax\n\tjne 2f\n\t"
        "1: push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-12\n\t"
        "mov 20(%%esp),%%ebx\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "mov 20(%%esp),%%edi\n\tmov %%edi,16(%%esp)\n\tlea 16(%%esp),%%edx\n\t"
        "sub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $32,%%esp\n\t.cfi_adjust_cfa_offset -32\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "2: pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $12"
        :: "i"(&SoundAI::FillSpeechRecordQueue) : "memory");
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071d730, nfs::audio::SoundAI::TakeSpeechRecordEntry);
NFS_DIAGNOSTIC_CODE(0x0071d730, nfs::audio::SoundAI::TakeSpeechRecordEntry);
NFS_BIND_CODE(0x00715b00, nfs::audio::SoundAI::RefillSpeechRecordQueueEntry);
NFS_DIAGNOSTIC_CODE(0x00715b00, nfs::audio::SoundAI::RefillSpeechRecordQueueEntry);
