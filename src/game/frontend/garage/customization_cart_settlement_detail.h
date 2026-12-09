#pragma once

#include <bit>
#include "game/frontend/garage/customization_cart_detail.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
void* NFS_THISCALL RecordAt_56f120(void*, unsigned char);
void NFS_THISCALL Store_56f270(void*, unsigned, void*);
void NFS_THISCALL SubtractClamped_56d7a0(void*, unsigned);
}
namespace nfs::attrib {
void NFS_THISCALL Apply_7af330(void*, void*, void*);
}

namespace nfs::frontend::customization_cart {
inline PendingPartCarrier* Carrier(SelectablePartLink* link) {
    return link != nullptr
        ? reinterpret_cast<PendingPartCarrier*>(reinterpret_cast<unsigned>(link) - 4u)
        : nullptr;
}
inline void* CurrentProfile() {
    return At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
}
inline unsigned TradeIn(SelectablePartRecord* saved) {
    if (saved == nullptr) {
        return 0;
    }
    const unsigned scoreBits = static_cast<volatile SelectablePartRecord*>(saved)->score;
    const int signedScore = std::bit_cast<int>(scoreBits);
    const long double quarter = static_cast<long double>(signedScore) *
        Global<const float>(NFS_AT(rdata_0089F71C));
    return static_cast<unsigned>(math::IntegerConversion::ToInt32(quarter));
}
} // namespace nfs::frontend::customization_cart
