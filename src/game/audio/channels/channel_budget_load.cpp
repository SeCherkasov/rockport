#include "game/audio/channels/channel_entry_selection.h"
#include "game/audio/banks/message_bank_record_table.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
int Span_8349fa(void* record, int index, unsigned* start, unsigned* length);
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = short __attribute__((may_alias));
volatile Word& Cell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
unsigned Byte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
// Span's EDX is observable on the zero-budget path. Transport its physical
// EDX:EAX pair without changing the accepted four-stack-word provider packet.
__attribute__((naked, noipa)) unsigned long long SpanReply(void*, int, unsigned*, unsigned*) {
    asm volatile("jmp %P[span]" :: [span] "i"(&Span_8349fa) : "memory");
}
} // namespace

// Native cells start at EBP-C: start, length, accumulated bytes. Span may
// publish either output and may change the channel, record table or budget.
unsigned ChannelEntrySelection::SumSpanLengths(void* nativeCells, unsigned count,
                                           unsigned channel) {
    const unsigned cells = reinterpret_cast<unsigned>(nativeCells);
    unsigned slot = channel + 4u;
    unsigned lastEdx = 0u;
    do {
        const int which = *reinterpret_cast<volatile Half*>(slot);
        const volatile auto& state = record_table_detail::TableState();
        const unsigned table = state.slotAddress;
        const unsigned record = Cell(table + static_cast<unsigned>(which) * 8u + 4u);
        const unsigned entry = Byte(channel + 0x92u + Byte(slot + 6u));
        const unsigned long long reply = SpanReply(reinterpret_cast<void*>(record),
            static_cast<int>(entry), reinterpret_cast<unsigned*>(cells),
            reinterpret_cast<unsigned*>(cells + 4u));
        lastEdx = static_cast<unsigned>(reply >> 32);
        if (static_cast<unsigned>(reply) != 0u) {
            const unsigned length = Cell(cells + 4u);
            Cell(cells + 8u) = Cell(cells + 8u) + length;
        }
        slot += 12u;
        --count;
    } while (count != 0u);
    return lastEdx;
}

// Own original EBP/local cells and conditional saved EBX/ESI cells survive
// the C++ slot walk. Output pointers passed to Span point at those real
// native locals; the helper's outgoing argument packet is private.
int ChannelEntrySelection::BudgetLoad() {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tsub $12,%%esp\n\t"
        "movzbl 2(%%eax),%%eax\n\tandl $0,-4(%%ebp)\n\tshr $2,%%eax\n\t"
        "test %%eax,%%eax\n\tjle 1f\n\t"
        "push %%ebx\n\t.cfi_offset 3,-24\n\tpush %%esi\n\t.cfi_offset 6,-28\n\t"
        "sub $96,%%esp\n\tpush %%edi\n\tpush %%eax\n\tlea -12(%%ebp),%%edx\n\tpush %%edx\n\t"
        "call %P[walk]\n\tmov %%eax,%%edx\n\tlea 108(%%esp),%%esp\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\tpop %%ebx\n\t.cfi_restore 3\n\t"
        "1: mov %[budget],%%ecx\n\txor %%eax,%%eax\n\ttest %%ecx,%%ecx\n\tje 2f\n\t"
        "mov -4(%%ebp),%%eax\n\timul $100,%%eax,%%eax\n\tcdq\n\tidiv %%ecx\n\t"
        "2: leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [walk] "i"(&SumSpanLengths),
           [budget] "m"(*reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C29F4)))
        : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00833562, nfs::audio::ChannelEntrySelection::BudgetLoad);
NFS_DIAGNOSTIC_CODE(0x00833562, nfs::audio::ChannelEntrySelection::BudgetLoad);
