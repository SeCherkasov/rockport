#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// ConstructStridedRecord, EA library unit 00.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x0078C5C0. A constructor with two strided runs of heads -- five at
// seventeen bytes and six at three hundred and fifty-three -- and one block
// clear of forty words that lies between them.
void* NFS_THISCALL ConstructStridedRecord_78c5c0(void* self) {
    auto& record = *static_cast<::nfs::copy::Bss_009B4C08*>(self);
    record.field_00_bits = 0u;
    record.field_11_bits = 0u;
    record.field_22_bits = 0u;
    record.field_33_bits = 0u;
    record.field_44_bits = 0u;
    record.field_F8 = nullptr;
    record.field_FC = 0u;
    record.field_100_bits = 0u;
    record.field_108 = nullptr;
    record.field_10C_bits = 0xffffffffu;
    auto* cursor = record.field_110;
    for (int index = 0; index < 6; ++index) {
        cursor->field_00_bits = 0u;
        ++cursor;
    }
    record.field_968 = 0u;
    record.field_96C_bits = 0u;
    record.field_970_bits = 0u;
    record.field_974 = 0u;
    record.field_975 = 0u;
    ::nfs::ZeroWordsBlock(static_cast<char*>(self) + 0x55, 0x28u);
    return self;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078c5c0, nfs::net::ConstructStridedRecord_78c5c0);
NFS_DIAGNOSTIC_CODE(0x0078c5c0, nfs::net::ConstructStridedRecord_78c5c0);
