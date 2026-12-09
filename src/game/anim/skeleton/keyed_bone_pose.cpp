#include "game/anim/skeleton/skeleton_pose.h"
#include "core/hook.h"
#include "game/anim/original_data/objects.h"
#include <cstddef>

namespace nfs::math {
void NFS_THISCALL ScaledQuaternionArgsToAffine(
    void*, float, float, float, float, float, float, float, int, int, int);
}

namespace nfs::anim {

// F = original ESP - 0x14. The masked path reuses saved ECX as its
// mutable count; the unmasked path leaves that original cell intact.
struct __attribute__((may_alias)) SkeletonPose::KeyedFrame {
    volatile unsigned savedEdi, savedEsi, savedEbp, savedEbx;
    volatile unsigned savedECX;
    volatile unsigned returnAddress;
    volatile unsigned records, matrices, selection;
};

namespace {
using AliasWord = unsigned __attribute__((may_alias));

unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile AliasWord*>(address);
}

struct BoneCursors {
    unsigned record, matrix, parent;
    void Advance() {
        record += 0x30;
        parent += 0x70;
        matrix += 0x40;
    }
};

// The accepted TC10 provider consumes ten raw words (seven float and
// three integer arguments). Preserve record read order and its physical
// EAX/EDX seed without converting floats through a C++ parameter packet.
__attribute__((naked, noipa))
void BuildRecord(void*, const void*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\t"
        "push %%edi\n\t.cfi_offset 7,-16\n\t"
        "mov 12(%%ebp),%%esi\n\tadd $36,%%esi\n\t"
        "mov 8(%%ebp),%%edi\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "mov 4(%%esi),%%eax\n\tmov (%%esi),%%ecx\n\t"
        "mov -4(%%esi),%%edx\n\tpush %%eax\n\t"
        "mov -8(%%esi),%%eax\n\tpush %%ecx\n\t"
        "mov -12(%%esi),%%ecx\n\tpush %%edx\n\t"
        "mov -16(%%esi),%%edx\n\tpush %%eax\n\t"
        "mov -20(%%esi),%%eax\n\tpush %%ecx\n\t"
        "mov -28(%%esi),%%ecx\n\tpush %%edx\n\t"
        "mov -32(%%esi),%%edx\n\tpush %%eax\n\t"
        "mov -36(%%esi),%%eax\n\tpush %%ecx\n\t"
        "push %%edx\n\tpush %%eax\n\t"
        "cmpl $0,16(%%ebp)\n\tjne 1f\n\t"
        "mov 4(%%esp),%%eax\n\tmov 8(%%esp),%%edx\n\t"
        "1: mov %%edi,%%ecx\n\tcall %P[build]\n\t"
        "lea -8(%%ebp),%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [build] "i"(&::nfs::math::ScaledQuaternionArgsToAffine) : "memory");
}

// The first product deliberately has different operand order in the two
// native loops. Each FSTP32 precedes the next loads, including aliases.
void ScaleRecordRows(unsigned matrix, unsigned record, bool selected) {
    if (selected) {
        asm volatile("flds (%[m])\n\tfmuls 12(%[r])\n\tfstps (%[m])"
                     : : [m] "r"(matrix), [r] "r"(record) : "st", "memory");
    } else {
        asm volatile("flds 12(%[r])\n\tfmuls (%[m])\n\tfstps (%[m])"
                     : : [m] "r"(matrix), [r] "r"(record) : "st", "memory");
    }
    asm volatile(
        "flds 16(%[m])\n\tfmuls 12(%[r])\n\tfstps 16(%[m])\n\t"
        "flds 12(%[r])\n\tfmuls 32(%[m])\n\tfstps 32(%[m])"
        : : [m] "r"(matrix), [r] "r"(record) : "st", "memory");
}

// The parent path rereads actual S8, then reads the installed cdecl3
// composition target only after preparing (out, parent, out). Return its
// complete physical EAX; the unmasked loop exposes the final reply.
__attribute__((naked, noipa))
unsigned ComposeParent(void*, const volatile unsigned*, unsigned, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $4,%%esp\n\t"
        "mov 12(%%ebp),%%ecx\n\tmov (%%ecx),%%ecx\n\t"
        "mov 16(%%ebp),%%eax\n\tshl $6,%%eax\n\t"
        "pushl 8(%%ebp)\n\tadd %%ecx,%%eax\n\t"
        "push %%eax\n\tpushl 8(%%ebp)\n\t"
        "mov 20(%%ebp),%%edx\n\tcall *(%%edx)\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : : "memory");
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned SkeletonPose::RunKeyed(void* skeleton, KeyedFrame* frame,
                                unsigned entrySelection, unsigned count) {
    static_assert(offsetof(KeyedFrame, savedECX) == 0x10);
    static_assert(offsetof(KeyedFrame, records) == 0x18);
    static_assert(offsetof(KeyedFrame, matrices) == 0x1c);
    static_assert(offsetof(KeyedFrame, selection) == 0x20);
    static_assert(sizeof(KeyedFrame) == 0x24);
    if (entrySelection != 0) {
        frame->savedECX = count;
        if (static_cast<int>(count) <= 0) return count;
        const unsigned records = frame->records;
        const unsigned matrices = frame->matrices;
        BoneCursors bone{records, matrices,
                         reinterpret_cast<unsigned>(skeleton) + 0x1c};
        unsigned index = 0;
        for (;;) {
            const unsigned selection = frame->selection;
            const unsigned wordOffset =
                static_cast<unsigned>(static_cast<int>(index) >> 5) * 4u;
            if ((ReadWord(selection + wordOffset) & (1u << (index & 31))) != 0) {
                BuildRecord(reinterpret_cast<void*>(bone.matrix),
                            reinterpret_cast<const void*>(bone.record), 1);
                ScaleRecordRows(bone.matrix, bone.record, true);
                const unsigned parent = ReadWord(bone.parent);
                if (static_cast<int>(parent) >= 0) {
                    ComposeParent(reinterpret_cast<void*>(bone.matrix),
                                  &frame->matrices, parent, NFS_AT(data_008EE51C));
                }
            }
            // The callback can change this original saved-ECX cell. Native
            // reads it even when the selection rejected the current bone.
            const unsigned limit = frame->savedECX;
            bone.Advance();
            ++index;
            if (static_cast<int>(index) >= static_cast<int>(limit)) return limit;
        }
    }

    if (static_cast<int>(count) <= 0) return count;
    const unsigned records = frame->records;
    const unsigned matrices = frame->matrices;
    BoneCursors bone{records, matrices,
                     reinterpret_cast<unsigned>(skeleton) + 0x1c};
    unsigned remaining = count;
    unsigned reply;
    do {
        BuildRecord(reinterpret_cast<void*>(bone.matrix),
                    reinterpret_cast<const void*>(bone.record), 0);
        ScaleRecordRows(bone.matrix, bone.record, false);
        reply = ReadWord(bone.parent);
        if (static_cast<int>(reply) >= 0) {
            reply = ComposeParent(reinterpret_cast<void*>(bone.matrix),
                                  &frame->matrices, reply, NFS_AT(data_008EE51C));
        }
        bone.Advance();
    } while (--remaining != 0);
    return reply;
}

unsigned SkeletonPose::PoseKeyed(void* skeleton, const void* records,
                                 void* matrices, const unsigned* selection) {
    KeyedFrame frame;
    frame.savedECX = reinterpret_cast<unsigned>(skeleton);
    frame.records = reinterpret_cast<unsigned>(records);
    frame.matrices = reinterpret_cast<unsigned>(matrices);
    frame.selection = reinterpret_cast<unsigned>(selection);
    const unsigned entrySelection = frame.selection;
    const unsigned count = ReadWord(reinterpret_cast<unsigned>(skeleton) + 8);
    return RunKeyed(skeleton, &frame, entrySelection, count);
}

// Capture selection before count, and count before PUSH EDI, exactly as
// native. The observed frame survives aligned C++ calls and is popped
// directly, including callback writes to the saved register/count cells.
__attribute__((naked, noipa)) unsigned NFS_THISCALL
SkeletonPose::PoseKeyedEntry(void*, const void*, void*, const unsigned*) {
    asm volatile(
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1,-8\n\t"
        "mov 16(%%esp),%%eax\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-12\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-16\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-20\n\t"
        "mov %%eax,%%edx\n\tmov 8(%%ecx),%%eax\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-24\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,24\n\t"
        "and $-16,%%esp\n\t"
        "push %%eax\n\tpush %%edx\n\tpush %%ebp\n\tpush %%ecx\n\t"
        "call %P[run]\n\tmov %%ebp,%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,12\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\t.cfi_def_cfa_offset 8\n\t"
        "pop %%ecx\n\t.cfi_restore 1\n\t.cfi_def_cfa_offset 4\n\tret $12\n\t"
        : : [run] "i"(&SkeletonPose::RunKeyed) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0049fcf0, nfs::anim::SkeletonPose::PoseKeyedEntry);
NFS_DIAGNOSTIC_CODE(0x0049fcf0, nfs::anim::SkeletonPose::PoseKeyedEntry);
