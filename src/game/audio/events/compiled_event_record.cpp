#include "game/audio/banks/aems_callback_tables.h"
#include "game/audio/events/compiled_event_record.h"
#include "game/audio/nodes/audio_node_list.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void* self);
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
volatile Word& W(unsigned address) { return *reinterpret_cast<volatile Word*>(address); }
volatile Half& H(unsigned address) { return *reinterpret_cast<volatile Half*>(address); }
unsigned B(unsigned address) { return *reinterpret_cast<volatile unsigned char*>(address); }
void* Pointer(unsigned address) { return reinterpret_cast<void*>(address); }
// Release's physical EDX survives the owner's final POPs. The named provider
// has one cdecl word and RET0; this tail captures its EDX:EAX without a wrapper.
__attribute__((naked, noipa)) unsigned long long ReleaseReply(unsigned) {
    asm volatile("jmp %P[release]" :: [release] "i"(&AudioRecordArena::Release) : "memory");
}
} // namespace

unsigned long long CompiledEventRecord::DestroyContents(unsigned handle, unsigned firstRecord) {
    // The first record is captured before the conditional saved homes. Every
    // allocation-base read afterwards remains late across the detach calls.
    AudioNodeList::Unlink(Pointer(firstRecord + 0x38u), Pointer(W(handle + 4u)));
    const unsigned secondNode = W(handle + 4u) + 8u;
    AudioNodeList::Unlink(Pointer(NFS_AT(bss_009C1BE8)), Pointer(secondNode));
    unsigned cursor = W(handle + 4u) + 0x18u;
    unsigned record = W(handle);
    if (B(record + 0x25u) != 0u) {
        MessageBankNodeLists::Remove0c(Pointer(W(handle + 8u)), Pointer(cursor));
        cursor += 0x14u;
    }

    // Fixed-size watcher entries. The record and bound can change in a call.
    unsigned count = H(W(handle) + 0x20u);
    if (count != 0u) {
        unsigned index = 0u;
        do {
            MessageBankNodeLists::RemoveWatcher(Pointer(cursor), Pointer(cursor + 8u));
            count = H(W(handle) + 0x20u);
            cursor += 0x1cu;
            ++index;
            if (index >= count) break;
        } while (true);
    }

    record = W(handle);
    if (B(record + 0x26u) != 0u) {
        MessageBankNodeLists::Remove08(Pointer(W(handle + 8u)), Pointer(cursor));
        const unsigned extra = B(cursor + 0x10u);
        cursor += extra * 4u + 0x14u;
    }
    count = H(W(handle) + 0x22u);
    if (count != 0u) {
        unsigned index = 0u;
        do {
            MessageBankNodeLists::RemoveHandle(Pointer(cursor), Pointer(cursor + 8u));
            const unsigned extra = B(cursor + 0x18u);
            cursor += extra * 4u + 0x1cu;
            count = H(W(handle) + 0x22u);
            ++index;
            if (index >= count) break;
        } while (true);
    }

    // Two pointer runs share one cursor, but resolve each offset against the
    // base that is live at that iteration, after any previous callback.
    record = W(handle);
    count = B(record + 0x24u);
    cursor = record + 0x3cu;
    if (count != 0u) {
        unsigned index = 0u;
        do {
            const unsigned offset = W(cursor);
            const unsigned item = offset + W(handle + 4u);
            cursor += 4u;
            const int kind = static_cast<signed char>(B(item + 0x10u));
            if (kind >= 0) {
                const unsigned target = W(reinterpret_cast<unsigned>(AemsCallbacks().stopPlayer) + static_cast<unsigned>(kind) * 4u);
                using Callback = void(void*);
                reinterpret_cast<Callback*>(target)(Pointer(item));
            }
            count = B(W(handle) + 0x24u);
            ++index;
            if (index >= count) break;
        } while (true);
    }
    count = B(W(handle) + 0x27u);
    if (count != 0u) {
        unsigned index = 0u;
        do {
            const unsigned offset = W(cursor);
            const unsigned item = offset + W(handle + 4u);
            cursor += 4u;
            const unsigned held = W(item + 8u);
            if (held != 0u) Guarded_831782(Pointer(held));
            count = B(W(handle) + 0x27u);
            ++index;
            if (index >= count) break;
        } while (true);
    }

    record = W(handle);
    H(record + 0x1cu) = static_cast<unsigned short>(H(record + 0x1cu) - 1u);
    const unsigned allocation = W(handle + 4u);
    const unsigned long long reply = ReleaseReply(allocation);
    // Native POP ECX drops the allocation argument; EDX is the provider's
    // physical residue. The raw entry restores its own saved registers next.
    return (reply & 0xffffffff00000000ull) | allocation;
}

int CompiledEventRecord::Destroy(void*) {
    asm volatile(
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "mov 12(%%esp),%%esi\n\txor %%ebx,%%ebx\n\tcmp %%ebx,12(%%esi)\n\tje 1f\n\t"
        "mov (%%esi),%%ecx\n\tpush %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-16\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-20\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[contents]\n\tadd $104,%%esp\n\t.cfi_adjust_cfa_offset -104\n\tmov %%eax,%%ecx\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "1: pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "xor %%eax,%%eax\n\tpop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        :: [contents] "i"(&DestroyContents) : "memory", "cc");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008196e8, nfs::audio::CompiledEventRecord::Destroy);
NFS_DIAGNOSTIC_CODE(0x008196e8, nfs::audio::CompiledEventRecord::Destroy);
