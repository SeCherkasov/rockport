#include "game/file/archives/chunk_clear_gate.h"
#include "game/file/archives/chunk_loader.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
struct __attribute__((may_alias)) ChunkClearArguments {
    void* volatile chunks;
    volatile unsigned bytes;
};
static_assert(sizeof(ChunkClearArguments) == 8);
static_assert(offsetof(ChunkClearArguments, bytes) == 4);
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& Cell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
}

unsigned ChunkRun::ClearHeadersBorrowed(volatile ChunkClearArguments* arguments) {
    // Native reads S8 before S4; its untouched reply on an empty run is S8.
    unsigned reply = arguments->bytes;
    unsigned at = reinterpret_cast<unsigned>(arguments->chunks);
    const unsigned end = at + reply;
    while (at < end) {
        const unsigned tag = Cell(at);
        const unsigned bytes = Cell(at + 4u);
        const unsigned next = at + bytes + 8u;
        // SETNE AL / DEC AL keeps the high bytes of the previous EAX.
        reply = (reply & 0xffffff00u) | (tag == 0xb3320000u ? 0xffu : 0u);
        // The native AND reads a full word even for a different tag.
        reply &= static_cast<volatile unsigned&>(::nfs::file::ChunkClearMask());
        if ((reply & 0xffu) == 0) {
            if ((tag & 0x80000000u) != 0) {
                reply = ClearHeaders(reinterpret_cast<void*>(at + 8u), bytes);
                Cell(at + 4u) = 0;
            }
            Cell(at) = 0;
        }
        at = next;
    }
    return reply;
}

unsigned ChunkRun::ClearHeaders(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&ClearHeadersBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}
}  // namespace nfs::file
NFS_BIND_CODE(0x0064ab00, nfs::file::ChunkRun::ClearHeaders);
NFS_DIAGNOSTIC_CODE(0x0064ab00, nfs::file::ChunkRun::ClearHeaders);
