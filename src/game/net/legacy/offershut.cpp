#include "game/memory/allocation/heap.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/cweboffer.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void Destroy_8550c0(void* record);
}  // namespace nfs::net



// The web offer's shutdown, reached from CWebOfferUG2::Finished
// (net/cwebofferug2.cpp) and the telemetry holder (net/telemetry.cpp).

namespace nfs::net {
namespace {

// 0x008550C0 -- record teardown, cdecl, one word.
using ShutRecordFn = void(void* record);
// 0x0078AF60 -- heap free relay (jmp 0x004655F0), cdecl, one word.

}  // namespace

// 0x008428E0, 51 bytes. Null `offer` is refused. The record at +0x1224 is
// torn down (0x008550C0) when present, then the block at +0x108 is freed
// (0x0078AF60) when present; the offer itself stays. Answers 0. Cdecl,
// bare `ret`.
int Shut_8428e0(void* offer) {
    auto* const cWebOffer = static_cast<::nfs::net::CWebOffer*>(offer);
    if (offer != nullptr) {
        void* const record = cWebOffer->field_1224;
        if (record != nullptr) {
            ::nfs::Named<ShutRecordFn>(&::nfs::net::Destroy_8550c0)(record);
        }
        void* const block = cWebOffer->field_108;
        if (block != nullptr) {
            ::nfs::memory::HeapFree(block);
        }
    }
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008428e0, nfs::net::Shut_8428e0);
NFS_DIAGNOSTIC_CODE(0x008428e0, nfs::net::Shut_8428e0);
