#include "game/input/events/typed_character_sequences.h"
#include "core/hook.h"

namespace nfs::input {

void NFS_THISCALL TypedCharacterSequences::Feed(TypedSequenceState*, char) {
    // Native ECX is held across the operation; the original S+4 word remains
    // writable as the row cursor after its initial BYTE character read.
    asm volatile("leal 4(%%esp),%%eax\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        :: "i"(&FeedIncoming) : "memory");
}

}  // namespace nfs::input

NFS_BIND_CODE(0x0065d9e0, nfs::input::TypedCharacterSequences::Feed);
NFS_DIAGNOSTIC_CODE(0x0065d9e0, nfs::input::TypedCharacterSequences::Feed);
