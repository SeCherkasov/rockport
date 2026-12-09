#include "game/frontend/messages/femessageresponse.h"

#include "core/hook.h"

namespace nfs::frontend {

unsigned FEMessageResponse::FindClosingResponse(unsigned index) const {
    // 5B0144..155 holds the count and only reads the array on the scan path.
    const auto* const fields = static_cast<const volatile FEMessageResponse*>(this);
    const unsigned count = fields->field_10;
    if (index == count - 1u) {
        return count;
    }
    const unsigned records = reinterpret_cast<unsigned>(fields->field_14);
    unsigned current = records + index * 12u;
    unsigned position = index;
    unsigned depth = 1u;
    do {
        const unsigned kind =
            *reinterpret_cast<const volatile unsigned*>(current + 12u);
        current += 12u;
        ++position;
        if (kind > 0x500u) {
            if (kind == 0x501u) {
                --depth;
            }
        } else if (kind == 0x500u) {
            if (depth == 1u) {
                depth = 0u;
            }
        } else if (kind >= 0x300u && kind <= 0x301u) {
            ++depth;
        }
    } while (position < count && depth != 0u);
    return position;
}

unsigned NFS_THISCALL FEMessageResponse::FindClosingResponseEntry(
    const FEMessageResponse* self, unsigned index) {
    // The native index is held before the count read; there are no callbacks,
    // stores, or later reads of the original argument home in this query.
    return self->FindClosingResponse(index);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b0140, nfs::frontend::FEMessageResponse::FindClosingResponseEntry);
NFS_DIAGNOSTIC_CODE(0x005b0140, nfs::frontend::FEMessageResponse::FindClosingResponseEntry);
