#include "game/video/playback/mad_frame_pool.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

#include <cstddef>

namespace nfs::video {
namespace {
using Word = unsigned __attribute__((may_alias));

struct __attribute__((may_alias)) FrameLink {
    Word next;
    Word previous;
};
struct __attribute__((may_alias)) MadFrameLists {
    unsigned char unk_00[0x20];
    FrameLink active;
    FrameLink available;
};
struct __attribute__((may_alias)) MadFramePrefix {
    unsigned unk_00;
    void* surface;
    FrameLink link;
    volatile unsigned kind;
};
static_assert(sizeof(FrameLink) == 8);
static_assert(offsetof(MadFrameLists, active) == 0x20);
static_assert(offsetof(MadFrameLists, available) == 0x28);
static_assert(offsetof(MadFramePrefix, link) == 8);
static_assert(offsetof(MadFramePrefix, kind) == 0x10);
static_assert(sizeof(MadFramePrefix) == 0x14);

volatile Word& Cell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
void* MadFramePool::Take(void* codec, unsigned kind, const char* emptyMessage) {
    const unsigned available = reinterpret_cast<unsigned>(codec) +
                               offsetof(MadFrameLists, available);
    if (Cell(available) == available) {
        // Existing one-word cdecl diagnostic boundary; its result is ignored.
        ::nfs::CodeAt<int(const char*)>(0x00862d36u)(emptyMessage);
        return nullptr;
    }

    // Native reads the head again, then holds both node links before splicing.
    const unsigned node = Cell(available);
    const unsigned next = Cell(node);
    const unsigned previous = Cell(node + 4u);
    Cell(previous) = next;
    Cell(next + 4u) = previous;
    Cell(node) = 0xbu;
    Cell(node + 4u) = 0xbu;

    const unsigned frame = node - 8u;
    unsigned queued = frame != 0 ? node : 0u;
    // Preserve the native NEG/SBB/AND null-frame guard even though the
    // following native unchecked stores would fault when queued is zero.
    asm volatile("" : "+r"(queued) : : "memory");
    const unsigned active = reinterpret_cast<unsigned>(codec) +
                            offsetof(MadFrameLists, active);
    const unsigned tail = Cell(active + 4u);
    Cell(tail) = queued;
    Cell(active + 4u) = queued;
    Cell(queued + 4u) = tail;
    Cell(queued) = active;
    Cell(frame + offsetof(MadFramePrefix, kind)) = kind;
    return reinterpret_cast<void*>(frame);
}

// 7FA552 and 7FA5A3: receiver in ECX, no stack words, full pointer in EAX.
__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL MadFramePool::TakeReference(void* codec) {
    return Take(codec, 2u, reinterpret_cast<const char*>(NFS_AT(rdata_008C2868)));
}

__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL MadFramePool::TakeBidirectional(void* codec) {
    return Take(codec, 1u, reinterpret_cast<const char*>(NFS_AT(rdata_008C28D0)));
}

// 7FAA62 reads both actual argument homes only after allocation returns.
// The constructor consumes height first, then width, in its two-word packet.
__attribute__((noipa, force_align_arg_pointer))
unsigned MadFramePool::AddBorrowed(unsigned codec, volatile unsigned* nativeFrame) {
    using Allocate = void*(unsigned size);
    using Construct = void* NFS_THISCALL(void*, unsigned width, unsigned height);
    unsigned frame = reinterpret_cast<unsigned>(
        ::nfs::CodeAt<Allocate>(0x007fa3d4u)(sizeof(MadFramePrefix)));
    if (frame != 0) {
        auto* const incoming = reinterpret_cast<volatile Word*>(nativeFrame);
        const unsigned height = incoming[3];
        const unsigned width = incoming[2];
        frame = reinterpret_cast<unsigned>(::nfs::CodeAt<Construct>(0x007fa486u)(
            reinterpret_cast<void*>(frame), width, height));
    }
    unsigned link = frame != 0 ? frame + offsetof(MadFramePrefix, link) : 0u;
    // The native failure path still publishes a zero link, then stores through
    // it unchecked. Keep the guard across that path instead of assuming success.
    asm volatile("" : "+r"(link) : : "memory");
    const unsigned head = codec + offsetof(MadFrameLists, available);
    const unsigned first = Cell(head);
    Cell(head) = link;
    Cell(first + 4u) = link;
    Cell(link + 4u) = head;
    Cell(link) = first;
    return link;
}

// Receiver in ECX, actual width/height remain at EBP+8/+12. Only the
// borrowed-home bridge is assembly; allocation and publication are C++.
__attribute__((naked, noipa))
unsigned NFS_THISCALL MadFramePool::AddAvailable(void*, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\tmov %%ecx,%%esi\n\t"
        "push %%ebp\n\tpush %%esi\n\tcall %P[add]\n\tadd $8,%%esp\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $8"
        :: [add] "i"(&AddBorrowed) : "memory");
}

// 7FA5F4 answers the frame while references remain, otherwise its link.
__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL MadFramePool::Release(void* codec, void* entry) {
    const unsigned frame = reinterpret_cast<unsigned>(entry);
    const unsigned count = frame + offsetof(MadFramePrefix, kind);
    Cell(count) = Cell(count) - 1u;
    // Native CMP is a separate load after DEC, including unsigned wrap bits.
    if (static_cast<int>(Cell(count)) > 0) return entry;
    const unsigned node = frame + offsetof(MadFramePrefix, link);
    const unsigned next = Cell(node);
    const unsigned previous = Cell(node + 4u);
    Cell(previous) = next;
    Cell(next + 4u) = previous;
    Cell(node) = 0xbu;
    Cell(node + 4u) = 0xbu;
    const unsigned head = reinterpret_cast<unsigned>(codec) +
                          offsetof(MadFrameLists, available);
    const unsigned tail = Cell(head + 4u);
    Cell(tail) = node;
    Cell(head + 4u) = node;
    Cell(node + 4u) = tail;
    Cell(node) = head;
    return reinterpret_cast<void*>(node);
}
}  // namespace nfs::video

NFS_BIND_CODE(0x007fa552, nfs::video::MadFramePool::TakeReference);
NFS_DIAGNOSTIC_CODE(0x007fa552, nfs::video::MadFramePool::TakeReference);
NFS_BIND_CODE(0x007fa5a3, nfs::video::MadFramePool::TakeBidirectional);
NFS_DIAGNOSTIC_CODE(0x007fa5a3, nfs::video::MadFramePool::TakeBidirectional);
NFS_BIND_CODE(0x007faa62, nfs::video::MadFramePool::AddAvailable);
NFS_DIAGNOSTIC_CODE(0x007faa62, nfs::video::MadFramePool::AddAvailable);
NFS_BIND_CODE(0x007fa5f4, nfs::video::MadFramePool::Release);
NFS_DIAGNOSTIC_CODE(0x007fa5f4, nfs::video::MadFramePool::Release);
