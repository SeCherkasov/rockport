#include "game/file/archives/solid_list_chunk_bindings.h"
#include "game/file/archives/section_texture_bindings.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape24 {
// Accepted platform child walker, also bound at native 6BE490.
bool WalkBlocks_6be460(const void* base);
}

namespace nfs::file {
namespace {
struct __attribute__((may_alias)) SolidSectionLinks {
    SolidSectionLinks* volatile next;
    SolidSectionLinks* volatile previous;
};
static_assert(sizeof(SolidSectionLinks) == 8);
static_assert(offsetof(SolidSectionLinks, previous) == 4);
enum HeaderAction : unsigned { Done, Advance, ClearSection, UnloadPlatform };
}

__attribute__((force_align_arg_pointer, noipa))
unsigned long long SolidListChunkBindings::PrepareHeaderChild(
        SolidListChunk* child, unsigned end, void* volatile* outgoing) {
    if (reinterpret_cast<unsigned>(child) >= end) return Done;
    const unsigned tag = child->tag;
    if (tag == 0x00134002u) {
        auto* const section = reinterpret_cast<SolidSectionLinks*>(
            reinterpret_cast<unsigned>(child) + 8u);
        SolidSectionLinks* const next = section->next;
        SolidSectionLinks* const previous = section->previous;
        previous->next = next;
        // Native publishes the actual S-10 argument before the second link
        // store. That store may replace the argument seen by Clear.
        *outgoing = section;
        next->previous = previous;
        return (static_cast<unsigned long long>(
                    reinterpret_cast<unsigned>(section)) << 32) | ClearSection;
    }
    if (tag == 0x80134008u) {
        *outgoing = child;
        return UnloadPlatform;
    }
    return Advance;
}

__attribute__((force_align_arg_pointer, noipa))
SolidListChunk* SolidListChunkBindings::AdvanceHeaderChild(SolidListChunk* child) {
    // Both the callbacks and the retirement-count publication precede this
    // fresh size read; the held end of the enclosing header is not rebuilt.
    const unsigned bytes = child->payloadBytes;
    return reinterpret_cast<SolidListChunk*>(
        reinterpret_cast<unsigned>(child) + bytes + 8u);
}

__attribute__((force_align_arg_pointer, noipa))
void SolidListChunkBindings::PublishHeaderRetirementCount(unsigned heldCount) {
    // The boundary captured this word before discarding the Clear argument.
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_00915180)) = heldCount - 1u;
}

void* SolidListChunkBindings::UnloadHeader(SolidListChunk*) {
    asm volatile(
        "mov 4(%%esp),%%eax\n\t"
        "cmpl $0x80134001,(%%eax)\n\t"
        "je 1f\n\t"
        "xor %%eax,%%eax\n\t"
        "ret\n\t"
        "1:\n\t"
        "mov 4(%%eax),%%ecx\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-8\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-12\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-16\n\t"
        "lea 8(%%eax),%%esi\n\t"
        "lea 8(%%eax,%%ecx),%%ebx\n\t"
        "xor %%edi,%%edi\n\t"
        "2:\n\t"
        // Keep private helper packets below the actual provider word F-4.
        "sub $32,%%esp\n\t"
        ".cfi_adjust_cfa_offset 32\n\t"
        "lea 28(%%esp),%%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[prepare]\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "add $32,%%esp\n\t"
        ".cfi_adjust_cfa_offset -32\n\t"
        "test %%eax,%%eax\n\t"
        "jz 5f\n\t"
        "cmp $2,%%eax\n\t"
        "je 3f\n\t"
        "cmp $3,%%eax\n\t"
        "je 4f\n\t"
        "jmp 6f\n\t"
        "3:\n\t"
        "mov %%edx,%%edi\n\t"
        "sub $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[clear]\n\t"
        "mov %[count],%%eax\n\t"
        "add $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "sub $32,%%esp\n\t"
        ".cfi_adjust_cfa_offset 32\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[retireCount]\n\t"
        "add $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "add $32,%%esp\n\t"
        ".cfi_adjust_cfa_offset -32\n\t"
        "jmp 6f\n\t"
        "4:\n\t"
        "sub $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[platform]\n\t"
        "add $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "6:\n\t"
        "sub $32,%%esp\n\t"
        ".cfi_adjust_cfa_offset 32\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[advance]\n\t"
        "add $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "add $32,%%esp\n\t"
        ".cfi_adjust_cfa_offset -32\n\t"
        "mov %%eax,%%esi\n\t"
        "jmp 2b\n\t"
        "5:\n\t"
        "mov %%edi,%%eax\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "ret\n\t"
        : : [prepare] "i"(&SolidListChunkBindings::PrepareHeaderChild),
            [advance] "i"(&SolidListChunkBindings::AdvanceHeaderChild),
            [retireCount] "i"(&SolidListChunkBindings::PublishHeaderRetirementCount),
            [clear] "i"(&SectionTextureBindings::Clear),
            [platform] "i"(&nfs::shape24::WalkBlocks_6be460),
            [count] "m"(*reinterpret_cast<volatile unsigned*>(NFS_AT(bss_00915180))));
}

}  // namespace nfs::file

NFS_BIND_CODE(0x005073E0, nfs::file::SolidListChunkBindings::UnloadHeader);
NFS_DIAGNOSTIC_CODE(0x005073E0, nfs::file::SolidListChunkBindings::UnloadHeader);
