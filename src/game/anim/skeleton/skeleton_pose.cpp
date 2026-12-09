#include "game/anim/skeleton/skeleton_pose.h"
#include "core/hook.h"
#include "core/field.h"
#include "game/anim/original_data/objects.h"
#include <cstddef>

namespace nfs::anim {

// F = original S - 0x14. These are the native cells, not copied values.
// The initial PUSH ECX becomes the count scratch after all four homes.
struct SkeletonPose::CompositionFrame {
    volatile unsigned savedEdi, savedEsi, savedEbp, savedEbx;
    volatile int count;
    volatile unsigned returnAddress;
    unsigned char* volatile sources;
    unsigned char* volatile destination;
    const volatile unsigned* volatile selection;
};

namespace {

using ComposeMatrix = void(void* destination, const void* source,
                          const void* bindMatrix);

// An advancing view, not a declaration of the complete skeleton format.
class BindMatrixCursor {
public:
    explicit BindMatrixCursor(void* payload)
        : matrix_(static_cast<unsigned char*>(payload) + 0x40) {}
    const void* Current() const { return matrix_; }
    void Next() { matrix_ += 0x70; }
private:
    unsigned char* matrix_;
};

class PoseMatrixCursor {
public:
    explicit PoseMatrixCursor(unsigned char* matrix) : matrix_(matrix) {}
    unsigned char* Current() const { return matrix_; }
    void Next() { matrix_ += 0x40; }
private:
    unsigned char* matrix_;
};

void Compose(unsigned char* destination, const unsigned char* source,
             const void* bindMatrix) {
    // The installed composition function is selected afresh for each bone.
    // Its implementation and private incoming/outgoing frame are inherited.
    (*reinterpret_cast<ComposeMatrix**>(NFS_AT(data_008EE51C)))(
        destination, source, bindMatrix);
}

// Native does not perform six independent swaps. The lower words are held
// across subsequent x87 loads/stores, and the two paths publish them at
// different points. Keep the ordered memory operations in one short block;
// FLD/FSTP also retain the original signalling-NaN conversion boundary.
void TransposeSelected(unsigned char* matrix) {
    unsigned physicalReply;
    asm volatile(
        "flds 4(%[m])\n\t"
        "mov 16(%[m]),%%ecx\n\t"
        "fstps 16(%[m])\n\t"
        "flds 8(%[m])\n\t"
        "mov 32(%[m]),%%edx\n\t"
        "mov 48(%[m]),%%eax\n\t"
        "fstps 32(%[m])\n\t"
        "flds 12(%[m])\n\t"
        "mov %%ecx,4(%[m])\n\t"
        "mov 36(%[m]),%%ecx\n\t"
        "fstps 48(%[m])\n\t"
        "flds 24(%[m])\n\t"
        "mov %%edx,8(%[m])\n\t"
        "mov 52(%[m]),%%edx\n\t"
        "fstps 36(%[m])\n\t"
        "flds 28(%[m])\n\t"
        "mov %%eax,12(%[m])\n\t"
        "mov 56(%[m]),%%eax\n\t"
        "fstps 52(%[m])\n\t"
        "flds 44(%[m])\n\t"
        "fstps 56(%[m])\n\t"
        "mov %%ecx,24(%[m])\n\t"
        "mov %%edx,28(%[m])\n\t"
        "mov %%eax,44(%[m])\n\t"
        : "=&a"(physicalReply) : [m] "r"(matrix)
        : "ecx", "edx", "st", "memory");
}

unsigned TransposeAll(unsigned char* matrix) {
    unsigned physicalReply;
    asm volatile(
        "flds 4(%[m])\n\t"
        "mov 16(%[m]),%%edx\n\t"
        "fstps 16(%[m])\n\t"
        "flds 8(%[m])\n\t"
        "mov 32(%[m]),%%eax\n\t"
        "mov 48(%[m]),%%ecx\n\t"
        "fstps 32(%[m])\n\t"
        "flds 12(%[m])\n\t"
        "mov %%edx,4(%[m])\n\t"
        "mov 36(%[m]),%%edx\n\t"
        "fstps 48(%[m])\n\t"
        "flds 24(%[m])\n\t"
        "mov %%eax,8(%[m])\n\t"
        "mov 52(%[m]),%%eax\n\t"
        "fstps 36(%[m])\n\t"
        "flds 28(%[m])\n\t"
        "mov %%ecx,12(%[m])\n\t"
        "mov 56(%[m]),%%ecx\n\t"
        "fstps 52(%[m])\n\t"
        "flds 44(%[m])\n\t"
        "mov %%edx,24(%[m])\n\t"
        "fstps 56(%[m])\n\t"
        "mov %%eax,28(%[m])\n\t"
        "mov %%ecx,44(%[m])\n\t"
        : "=&a"(physicalReply) : [m] "r"(matrix)
        : "ecx", "edx", "st", "memory");
    return physicalReply;
}

}  // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned SkeletonPose::Run(void* skeleton, CompositionFrame* frame,
                           unsigned entrySelection) {
    static_assert(offsetof(CompositionFrame, count) == 0x10);
    static_assert(offsetof(CompositionFrame, sources) == 0x18);
    static_assert(offsetof(CompositionFrame, selection) == 0x20);
    const int count = frame->count;
    if (count <= 0) return entrySelection;

    // Native holds these cursors; callback writes to argument cells do not
    // redirect them. Only the selected path rereads mask and scratch count.
    PoseMatrixCursor destination(frame->destination);
    PoseMatrixCursor source(frame->sources);
    BindMatrixCursor bind(skeleton);
    if (entrySelection != 0) {
        unsigned index = 0;
        unsigned reply;
        do {
            const volatile unsigned* const selection = frame->selection;
            if ((selection[index >> 5] & (1u << (index & 31))) != 0) {
                Compose(destination.Current(), source.Current(), bind.Current());
                TransposeSelected(destination.Current());
            }
            reply = static_cast<unsigned>(frame->count);
            ++index;
            bind.Next();
            source.Next();
            destination.Next();
        } while (static_cast<int>(index) < static_cast<int>(reply));
        return reply;
    }

    unsigned left = static_cast<unsigned>(count);
    unsigned reply;
    do {
        Compose(destination.Current(), source.Current(), bind.Current());
        reply = TransposeAll(destination.Current());
        bind.Next();
        source.Next();
        destination.Next();
    } while (--left != 0);
    return reply;
}

__attribute__((naked)) unsigned NFS_THISCALL
SkeletonPose::ComposeTransposed(void*, unsigned char*, unsigned char*,
                                const unsigned*) {
    asm volatile(
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "mov 16(%%esp),%%eax\n\t"
        "test %%eax,%%eax\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-12\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-16\n\t"
        "mov 8(%%ecx),%%ebp\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-20\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-24\n\t"
        "mov %%ebp,16(%%esp)\n\t"
        "mov %%esp,%%edx\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "pop %%ecx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret $12\n\t"
        : : [run] "i"(&SkeletonPose::Run) : "memory");
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0049fe50, nfs::anim::SkeletonPose::ComposeTransposed);
NFS_DIAGNOSTIC_CODE(0x0049fe50, nfs::anim::SkeletonPose::ComposeTransposed);
