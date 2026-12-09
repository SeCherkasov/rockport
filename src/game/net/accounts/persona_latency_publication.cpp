#include "game/net/rooms/request_storage.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* HeapAlloc(unsigned bytes, unsigned flags); }
namespace nfs::sweep13 { void* GetSingleton_796d30(); }

namespace nfs::net {
namespace {
static_assert(sizeof(unsigned) == 4 && sizeof(int) == 4 && sizeof(void*) == 4);
using Word = unsigned __attribute__((may_alias));
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
unsigned Bits(int value) { return __builtin_bit_cast(unsigned, value); }

unsigned PostLatencyText(PersonaRecordCache::Storage* self, unsigned reply) {
    asm volatile("call %P[post]"
        : "+a"(reply), "+c"(self)
        : [post] "i"(&PersonaRecordCache::PostStatusText)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
} // namespace

unsigned PersonaRecordCache::PublishLatencyArgument(
    Storage* self, const volatile unsigned* argument) {
    // The profile gate precedes all cache fields and the actual input read.
    unsigned reply = Read(NFS_AT(bss_0091CF90));
    if (Signed(Read(reply + 0x19cu)) < 2) return reply;
    auto& fields = *static_cast<volatile Storage*>(self);
    const unsigned current = Bits(fields.field_234);
    const unsigned value = *argument;
    const bool changedSign = ((current ^ value) & 0x80000000u) != 0u;
    // SUB wraps in both directions; each resulting DWORD is compared signed.
    if (!changedSign && Signed(current - value) <= 0x19 &&
        Signed(value - current) <= 0x19) return current;

    char* const built = fields.field_230;
    fields.field_234 = Signed(value);
    if (built == nullptr) {
        auto* const fresh = static_cast<char*>(memory::HeapAlloc(0x84u, 8u));
        fields.field_230 = fresh;
        *fresh = 0;
    }
    // Allocation callbacks may replace field_230: always read it afresh.
    reply = Bits(ParameterTextEditor::PutInteger(fields.field_230, 0x80,
        reinterpret_cast<const char*>(NFS_AT(rdata_008B6CAC, 0x10)), Signed(value)));
    return PostLatencyText(self, reply);
}

unsigned PersonaRecordCache::PublishLatencyLockedArgument(
    const volatile unsigned* argument) {
    auto* const mutex = reinterpret_cast<thread::SystemMutex*>(NFS_AT(lobbyRequestMutex));
    auto* const counter = reinterpret_cast<volatile void*>(NFS_AT(lobbyRequestCounter));
    thread::SystemMutex::Lock(mutex);
    platform::InterlockedIncrement(counter);
    const unsigned value = *argument;
    // Native pushes this word before the singleton query. Both calls borrow
    // that same physical outgoing cell; PublishLatencyEntry removes it.
    asm volatile("mov %[value],%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[global]\n\tmov %%eax,%%ecx\n\tcall %P[publish]\n\t"
        ".cfi_adjust_cfa_offset -4"
        : : [value] "r"(value), [global] "i"(&sweep13::GetSingleton_796d30),
            [publish] "i"(&PersonaRecordCache::PublishLatencyEntry)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    unsigned reply = platform::InterlockedDecrement(counter);
    // Existing native unlock captures the physical reply of its void import.
    // Seed EAX with the preceding decrement's full result as native does.
    auto* unlockReceiver = mutex;
    asm volatile("call %P[unlock]"
        : "+a"(reply), "+c"(unlockReceiver)
        : [unlock] "i"(&thread::SystemMutex::UnlockNative)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

unsigned PersonaRecordCache::PublishLatency(Storage* self, int latency) {
    const volatile unsigned argument = Bits(latency);
    return PublishLatencyArgument(self, &argument);
}
unsigned PersonaRecordCache::PublishLatencyLocked(int latency) {
    const volatile unsigned argument = Bits(latency);
    return PublishLatencyLockedArgument(&argument);
}

unsigned NFS_THISCALL PersonaRecordCache::PublishLatencyEntry(Storage*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&PublishLatencyArgument) : "memory");
}
unsigned NFS_STDCALL PersonaRecordCache::PublishLatencyLockedEntry(int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&PublishLatencyLockedArgument) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x00799d60, nfs::net::PersonaRecordCache::PublishLatencyEntry);
NFS_DIAGNOSTIC_CODE(0x00799d60, nfs::net::PersonaRecordCache::PublishLatencyEntry);
NFS_BIND_CODE(0x0079a150, nfs::net::PersonaRecordCache::PublishLatencyLockedEntry);
NFS_DIAGNOSTIC_CODE(0x0079a150, nfs::net::PersonaRecordCache::PublishLatencyLockedEntry);
