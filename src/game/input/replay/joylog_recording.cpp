#include "game/input/replay/joylog_buffer.h"
#include "game/input/replay/session.h"

#include <bit>

#include "core/hook.h"
#include "game/file/bfile_system.h"
#include "game/time/clock.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
}
namespace nfs::frontend {
long double SecondsSinceReading(unsigned reading);
}

namespace nfs::replay {
namespace {
typedef unsigned Word __attribute__((may_alias, aligned(1)));

constexpr float kRecordingWindowLimitSeconds = 30.0f;

struct RecordingWindow {
    unsigned byteCounts[2];
    unsigned timestamps[2];
    unsigned half;
};
static_assert(sizeof(RecordingWindow) == 0x14);
static_assert(offsetof(RecordingWindow, timestamps) == 0x08);
static_assert(offsetof(RecordingWindow, half) == 0x10);

// The selector starts at zero; the only store toggles bit zero.
constinit RecordingWindow recordingWindow{};

unsigned ReadWord(unsigned address) {
    const unsigned value = *reinterpret_cast<const volatile Word*>(address);
    asm volatile("" : : : "memory");
    return value;
}
void StoreWord(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
int Signed(unsigned value) { return std::bit_cast<int>(value); }

unsigned HalfAddress() {
    return Address(&recordingWindow.half);
}
unsigned CountAddress(unsigned half) {
    return Address(&recordingWindow.byteCounts[half]);
}
unsigned StampAddress(unsigned half) {
    return Address(&recordingWindow.timestamps[half]);
}

unsigned CurrentHalf() { return ReadWord(HalfAddress()); }
unsigned Stamp(unsigned half) { return ReadWord(StampAddress(half)); }

// The native branch tests parity of x87 C0|C2 after FCOMP against this fresh
// float cell. Unordered exits the wait; no intermediate float rounding is added.
bool BelowRecordingLimit(unsigned stamp) {
    const long double elapsed = frontend::SecondsSinceReading(stamp);
    const volatile float& limit = kRecordingWindowLimitSeconds;
    unsigned short status;
    unsigned char below;
    asm volatile(
        "fcomps %2\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tsetnp %0"
        : "=qm"(below), "=a"(status)
        : "m"(limit), "t"(elapsed)
        : "st", "cc", "memory");
    return below != 0;
}

void ChargeRecordingWindow(JoylogEntry* entry, int bytes) {
    if (BenchEnabled()) {
        StoreWord(Address(entry) + offsetof(JoylogEntry, width), static_cast<unsigned>(bytes));
        return;
    }
    const unsigned half = CurrentHalf();
    const unsigned countAddress = CountAddress(half);
    const unsigned used = ReadWord(countAddress) + static_cast<unsigned>(bytes);
    // Native publishes width only after loading/adding the old count.
    StoreWord(Address(entry) + offsetof(JoylogEntry, width), static_cast<unsigned>(bytes));
    StoreWord(countAddress, used);
    if (Signed(used) <= 0x800) return;

    // The first timestamp uses the already held half; subsequent calls reload
    // it, including every turn after yielding. Each limit read follows its call.
    if (BelowRecordingLimit(Stamp(half)) &&
        BelowRecordingLimit(Stamp(CurrentHalf()))) {
        do {
            file::THREAD_yield(1u);
        } while (BelowRecordingLimit(Stamp(CurrentHalf())));
    }
    const unsigned nextHalf = CurrentHalf() ^ 1u;
    StoreWord(HalfAddress(), nextHalf);
    StoreWord(CountAddress(nextHalf), 0u);
    const unsigned now = static_cast<unsigned>(time::bGetTicker());
    StoreWord(StampAddress(CurrentHalf()), now);
}

// Write is an accepted void operation. This boundary transports its physical
// EAX as raw bits, without assigning it an inferred source-level result type.
__attribute__((naked, noipa))
unsigned WriteReply(const char*, const void*, int) {
    asm volatile("jmp %P[write]" : : [write] "i"(&file::Write) : "memory");
}
}  // namespace

int JoylogBuffer::AppendRecordedEntry(JoylogBuffer* self, JoylogEntry* entry, int bytes) {
    ChargeRecordingWindow(entry, bytes);
    const unsigned position = ReadWord(Address(self) + offsetof(JoylogBuffer, position));
    const unsigned next = self->AddEntry(*entry, position);
    const unsigned base = ReadWord(Address(self) + offsetof(JoylogBuffer, windowBase));
    const unsigned remaining = next - base;
    const int room = Signed(base - next + 0x4000u);
    StoreWord(Address(self) + offsetof(JoylogBuffer, position), next);
    StoreWord(Address(self) + offsetof(JoylogBuffer, pending), remaining);
    StoreWord(Address(self) + offsetof(JoylogBuffer, streamEnd), next);
    if (room < 0x100 && Signed(remaining) > 0) {
        file::Write(self->path, self->data, Signed(remaining));
        const unsigned fresh = ReadWord(Address(self) + offsetof(JoylogBuffer, position));
        StoreWord(Address(self) + offsetof(JoylogBuffer, windowBase), fresh);
        StoreWord(Address(self) + offsetof(JoylogBuffer, pending), 0u);
        return Signed(fresh);
    }
    return Signed(next);
}

unsigned JoylogBuffer::FlushHeld(JoylogBuffer* self, int remaining) {
    const unsigned reply = WriteReply(self->path, self->data, remaining);
    const unsigned fresh = ReadWord(Address(self) + offsetof(JoylogBuffer, position));
    StoreWord(Address(self) + offsetof(JoylogBuffer, windowBase), fresh);
    StoreWord(Address(self) + offsetof(JoylogBuffer, pending), 0u);
    return reply;
}

// Native S-12/-8/-4 are the entry kind/width/value. The value is captured and
// published before the width input is read; actual saved ESI is S-16. Only the
// helper packet is new, below the gap. AddEntry receives the original record.
__attribute__((naked, noipa))
int NFS_THISCALL JoylogBuffer::AddData(JoylogBuffer*, unsigned, int, unsigned) {
    asm volatile(
        "sub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "mov 16(%%esp),%%eax\n\tmov %%eax,8(%%esp)\n\t"
        "mov 20(%%esp),%%eax\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-20\n\t"
        "mov %%ecx,%%esi\n\tmov 28(%%esp),%%ecx\n\t"
        "add $7,%%eax\n\tsar $3,%%eax\n\t"
        "mov %%ecx,4(%%esp)\n\t"
        "lea 4(%%esp),%%edx\n\tsub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[append]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "add $96,%%esp\n\t.cfi_adjust_cfa_offset -96\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $12"
        : : [append] "i"(&AppendRecordedEntry) : "eax", "ecx", "edx", "memory");
}

// Null returns zero, an empty held buffer returns its pointer bits, and a write
// returns the provider's full EAX. Saved ESI/EDI remain actual S-4/S-8 cells and
// are popped only after the helper has committed the fresh position.
__attribute__((naked, noipa))
unsigned JoylogBuffer::FlushOutput() {
    asm volatile(
        "mov " NFS_ASM_AT(replayCaptureBuffer, +0x0, 0x009258e0) ",%%eax\n\ttest %%eax,%%eax\n\tje 2f\n\t"
        "mov (%%eax),%%ecx\n\tmov 12(%%eax),%%edx\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "lea 12(%%eax),%%edi\n\tsub %%edx,%%ecx\n\t"
        "test %%ecx,%%ecx\n\tmov %%eax,%%esi\n\tjle 1f\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[flush]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "add $96,%%esp\n\t.cfi_adjust_cfa_offset -96\n\t"
        "1: pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "2: ret"
        : : [flush] "i"(&FlushHeld) : "eax", "ecx", "edx", "memory");
}
}  // namespace nfs::replay

NFS_BIND_CODE(0x0065fe90, nfs::replay::JoylogBuffer::AddData);
NFS_DIAGNOSTIC_CODE(0x0065fe90, nfs::replay::JoylogBuffer::AddData);
NFS_BIND_CODE(0x006606a0, nfs::replay::JoylogBuffer::FlushOutput);
NFS_DIAGNOSTIC_CODE(0x006606a0, nfs::replay::JoylogBuffer::FlushOutput);
NFS_BIND_CODE(0x006609b0, nfs::replay::JoylogBuffer::FlushOutput);
NFS_DIAGNOSTIC_CODE(0x006609b0, nfs::replay::JoylogBuffer::FlushOutput);
