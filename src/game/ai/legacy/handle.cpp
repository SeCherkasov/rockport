#include "game/sim/interface_index_storage.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {

// 0x00425200. Forty-eight-byte records at 0x0092D848. A record whose +0xC is
// zero counts as empty; otherwise the pointer at +0x4 is dereferenced once.
unsigned Handle_425200(unsigned index) {
    // The barrier keeps the base out of the two field reads: without it GCC
    // folds 0x0092D848 + 4 and + 0xC into their own literals, and make consts
    // then sees two addresses the original never names.
    const char* entry =
        reinterpret_cast<const char*>(::nfs::sim::RegisteredInterfaceIndices::Address()) + index * 48u;
    asm("" : "+r"(entry));
    if (*reinterpret_cast<const unsigned*>(entry + 0xc) == 0u) {
        return 0u;
    }
    return **reinterpret_cast<const unsigned* const*>(entry + 4);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00425200, nfs::ai::Handle_425200);
NFS_DIAGNOSTIC_CODE(0x00425200, nfs::ai::Handle_425200);
