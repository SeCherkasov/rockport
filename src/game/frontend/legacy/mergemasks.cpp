#include "game/input/controller.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/input/input_event_table.h"

namespace nfs::sweep14 {

// 0x00514B90. Each selected slot is read before the corresponding mask.
// FrontendGameInterface +0x40 receives the pad-loop index. The native
// product sets the pad count to one (stock 0x51692F); comparison keeps
// the original unchecked address calculation.
unsigned NFS_THISCALL MergeMasks_514b90(void*, unsigned char index) {
    unsigned result = 0;
    auto* const events = ::nfs::Opaque(&frontend::FrontendInputEvents()[0]);
    for (unsigned i = 0; i < ::nfs::Opaque(frontend::kFrontendInputEventCount); ++i) {
        const auto& event = events[i];
        const auto* const slot = ::nfs::Opaque(&event.slotValues[index]);
        const unsigned address = reinterpret_cast<unsigned>(slot);
        const unsigned value = static_cast<unsigned>(*slot);
        if (::nfs::input::controller::FrontendButton(address, value) != 0) {
            result |= event.mask;
        }
    }
    return result;
}

}  // namespace nfs::sweep14

NFS_BIND_CODE(0x00514b90, nfs::sweep14::MergeMasks_514b90);
NFS_DIAGNOSTIC_CODE(0x00514b90, nfs::sweep14::MergeMasks_514b90);
