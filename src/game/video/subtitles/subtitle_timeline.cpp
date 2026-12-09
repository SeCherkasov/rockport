#include "game/video/subtitles/subtitle_timeline.h"
#if defined(__x86_64__)
#include "game/math/scalar/integer_conversion.h"
#include <bit>

namespace nfs::video {
SubtitleRecord* SubtitleTimeline::RecordAt(SubtitleRecordTable& table, unsigned index) {
    return index > table.count ? nullptr : table.records + index;
}

SubtitleRecord* SubtitleTimeline::Find(SubtitleRecordTable& table, unsigned frameKey) {
    if (!table.count) return nullptr;
    unsigned low = ~0u, high = table.count;
    while (std::bit_cast<int>(high - low) > 1) {
        const unsigned middle = static_cast<unsigned>(std::bit_cast<int>(high + low) / 2);
        if (frameKey > table.records[middle].words[5]) low = middle;
        else high = middle;
    }
    // At an exact key the previous subtitle remains active for one frame.
    const unsigned first = std::bit_cast<int>(high - 1) > 0 ? high - 1 : 0;
    const unsigned last = table.count - 1;
    return table.records + (std::bit_cast<int>(first) >= std::bit_cast<int>(last) ? last : first);
}

SubtitleRecord* SubtitleTimeline::CurrentRecord(const SubtitlePlayback& player) {
    if (!player.timeline) return nullptr;
    const unsigned key = player.useFrame ? player.frame
        : static_cast<unsigned>(math::IntegerConversion::ToInt32FromFloatBits(std::bit_cast<unsigned>(player.position)));
    return Find(*player.timeline, key);
}
} // namespace nfs::video
#else
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"

namespace nfs::video {
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& Cell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned long long SearchResult(unsigned record, unsigned savedRegisters) {
    return static_cast<unsigned long long>(savedRegisters) << 32 | record;
}
constexpr unsigned RecordSize = 0x34;
constexpr unsigned FrameKeyOffset = 0x14;
} // namespace

void* NFS_THISCALL SubtitleTimeline::Clear(void* table) {
    const unsigned address = reinterpret_cast<unsigned>(table);
    // These are two ordered read/modify/write cells in the original.
    Cell(address) = Cell(address) & 0u;
    Cell(address + 4u) = Cell(address + 4u) & 0u;
    return table;
}

__attribute__((noipa, force_align_arg_pointer))
void* SubtitleTimeline::LookupIncoming(unsigned table, volatile unsigned* frame) {
    const unsigned index = frame[2];
    const unsigned count = Cell(table + 4u);
    if (count < index) return nullptr;
    // Equality deliberately permits the address immediately beyond the array.
    const unsigned records = Cell(table);
    return reinterpret_cast<void*>(records + index * RecordSize);
}

__attribute__((naked, noipa))
void* NFS_THISCALL SubtitleTimeline::RecordAt(void*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%ebp\n\tpush %%ecx\n\t"
        "call %P[lookup]\n\tleave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        :: [lookup] "i"(&LookupIncoming) : "memory");
}

// Frame starts at EBP-4: count, saved EBP, return, actual key argument.
// Negative cells are the conditional native ESI/EDI/EBX saves. Both the key
// inside the loop and the count after the loop remain borrowed, volatile homes.
__attribute__((noipa, force_align_arg_pointer))
unsigned long long SubtitleTimeline::SearchIncoming(volatile unsigned* frame,
    unsigned table, unsigned savedEbx, unsigned savedEsi, unsigned savedEdi) {
    unsigned count = Cell(table + 4u);
    frame[0] = count;
    if (count == 0) return SearchResult(0, 0);

    frame[-1] = savedEsi;
    frame[-2] = savedEdi;
    const unsigned records = Cell(table);
    unsigned high = count;
    unsigned low = 0xffffffffu;
    unsigned restore = 1;
    if (Signed(high + 1u) > 1) {
        frame[-3] = savedEbx;
        restore = 3;
        do {
            const unsigned wanted = frame[3];
            // Wrap the sum before signed halving toward zero, as LEA/CDQ/SAR.
            const unsigned middle = static_cast<unsigned>(Signed(high + low) / 2);
            const unsigned key = Cell(records + middle * RecordSize + FrameKeyOffset);
            if (wanted > key) low = middle;
            else high = middle;
        } while (Signed(high - low) > 1);
        count = frame[0];
    }
    const unsigned below = high - 1u;
    const unsigned first = Signed(below) > 0 ? below : 0;
    const unsigned last = count - 1u;
    const unsigned index = Signed(first) >= Signed(last) ? last : first;
    return SearchResult(records + index * RecordSize, restore);
}

// Search owns the algorithm above; this front reserves its original homes.
// The private helper packet is below every native save cell.
__attribute__((naked, noipa))
void* NFS_THISCALL SubtitleTimeline::Find(void*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%ecx\n\t"
        "sub $32,%%esp\n\tpush %%edi\n\tpush %%esi\n\tpush %%ebx\n\tpush %%ecx\n\t"
        "lea -4(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[search]\n\t"
        "test $2,%%edx\n\tjz 1f\n\tmov -16(%%ebp),%%ebx\n\t1:\n\t"
        "test $1,%%edx\n\tjz 2f\n\tmov -12(%%ebp),%%edi\n\tmov -8(%%ebp),%%esi\n\t2:\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        :: [search] "i"(&SearchIncoming) : "memory");
}

// This boundary keeps the original callback packets and conditional save cells.
// In particular flags are read again after the record destructor iterator.
__attribute__((naked, noipa))
void* NFS_THISCALL SubtitleTimeline::DeleteRecordBlock(void*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\ttestb $2,8(%%ebp)\n\t"
        "push %%edi\n\t.cfi_offset 7,-12\n\tmov %%ecx,%%edi\n\tjz 1f\n\t"
        ".cfi_remember_state\n\tpush %%esi\n\t.cfi_offset 6,-16\n\t"
        // 7F84E4 is the existing empty record destructor; 7F1BF7 iterates it.
        "push $" NFS_ASM_CODE(8357092) "\n\tlea -4(%%edi),%%esi\n\t"
        "push (%%esi)\n\tpush $52\n\tpush %%edi\n\tcall " NFS_ASM_CODE(8330231) "\n\t"
        "testb $1,8(%%ebp)\n\tjz 2f\n\tpush %%esi\n\t"
        // 909E58 is the existing cdecl allocation-release callback cell.
        "call *" NFS_ASM_AT(data_00909E58, +0x0, 0x00909e58) "\n\tpop %%ecx\n\t2:\n\tmov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\tjmp 4f\n\t1:\n\t.cfi_restore_state\n\t"
        "testb $1,8(%%ebp)\n\tjz 3f\n\tpush %%edi\n\t"
        "call *" NFS_ASM_AT(data_00909E58, +0x0, 0x00909e58) "\n\tpop %%ecx\n\t3:\n\tmov %%edi,%%eax\n\t4:\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\tret $4" ::: "memory");
}

// An empty timeline passes incoming EAX through. A nonempty one publishes the
// cleared pointer only after deleting its allocation; count is always cleared.
__attribute__((naked, noipa))
unsigned NFS_THISCALL SubtitleTimeline::Release(void*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tmov (%%esi),%%ecx\n\ttest %%ecx,%%ecx\n\tjz 1f\n\t"
        "push $3\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[destroy]\n\t"
        ".cfi_adjust_cfa_offset -4\n\tandl $0,(%%esi)\n\t1:\n\tandl $0,4(%%esi)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [destroy] "i"(&DeleteRecordBlock) : "memory");
}

// Exact direct search consumer: retain the table across the existing ST0
// conversion boundary (7C4B80), including its native FLD and rounding width.
__attribute__((naked, noipa))
void* NFS_THISCALL SubtitleTimeline::CurrentRecord(void*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov 112(%%ecx),%%esi\n\ttest %%esi,%%esi\n\tjz 2f\n\t"
        "cmpl $0,116(%%ecx)\n\tjz 1f\n\tpush 68(%%ecx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "jmp 3f\n\t1:\n\t.cfi_adjust_cfa_offset -4\n\t"
        "flds 72(%%ecx)\n\tcall " NFS_ASM_TRUNCATE_X87 "\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t3:\n\tmov %%esi,%%ecx\n\tcall %P[find]\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_remember_state\n\tpop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret\n\t2:\n\t.cfi_restore_state\n\t"
        "xor %%eax,%%eax\n\tpop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [find] "i"(&Find) : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007f8518, nfs::video::SubtitleTimeline::Clear);
NFS_DIAGNOSTIC_CODE(0x007f8518, nfs::video::SubtitleTimeline::Clear);
NFS_BIND_CODE(0x007f8522, nfs::video::SubtitleTimeline::RecordAt);
NFS_DIAGNOSTIC_CODE(0x007f8522, nfs::video::SubtitleTimeline::RecordAt);
NFS_BIND_CODE(0x007f853a, nfs::video::SubtitleTimeline::Find);
NFS_DIAGNOSTIC_CODE(0x007f853a, nfs::video::SubtitleTimeline::Find);
NFS_BIND_CODE(0x007f9110, nfs::video::SubtitleTimeline::Release);
NFS_DIAGNOSTIC_CODE(0x007f9110, nfs::video::SubtitleTimeline::Release);
NFS_BIND_CODE(0x007f9129, nfs::video::SubtitleTimeline::DeleteRecordBlock);
NFS_DIAGNOSTIC_CODE(0x007f9129, nfs::video::SubtitleTimeline::DeleteRecordBlock);
NFS_BIND_CODE(0x007f7bed, nfs::video::SubtitleTimeline::CurrentRecord);
NFS_DIAGNOSTIC_CODE(0x007f7bed, nfs::video::SubtitleTimeline::CurrentRecord);
#endif
