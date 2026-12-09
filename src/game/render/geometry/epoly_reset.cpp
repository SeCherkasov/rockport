#include "core/hook.h"
#include "core/original.h"
#include "game/render/legacy/epoly.h"

namespace nfs::b15 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

}  // namespace

}  // namespace nfs::b15

namespace nfs::render {

// =========================================================== unknown ====

using nfs::b15::At;
using nfs::b15::Bytes;

// 0x006C0A30. Reset of a fixed block: 64.0f in four places, 0x80808080 in
// four more, 1.0f in five, zero everywhere else, and a byte at +0x90.
void* NFS_THISCALL Reset_6c0a30(void* self) {
    auto* const poly = static_cast<::nfs::render::ePoly*>(self);
    const unsigned kSixtyFour = 0x42800000u;   // 64.0f
    const unsigned kOne = 0x3f800000u;         // 1.0f
    poly->field_10 = kSixtyFour;
    poly->field_20 = kSixtyFour;
    poly->field_24 = kSixtyFour;
    poly->field_34 = kSixtyFour;
    poly->field_80 = 0x80808080u;
    poly->field_84 = 0x80808080u;
    poly->field_88 = 0x80808080u;
    poly->field_8c = 0x80808080u;
    poly->field_0 = 0u;
    poly->field_4 = 0u;
    poly->field_8 = 0u;
    poly->field_14 = 0u;
    poly->field_18 = 0u;
    poly->field_28 = 0u;
    poly->field_30 = 0u;
    poly->field_38 = 0u;
    poly->field_40 = 0u;
    poly->field_44 = 0u;
    poly->field_48 = kOne;
    poly->field_4c = 0u;
    poly->field_50 = kOne;
    poly->field_54 = kOne;
    poly->field_58 = 0u;
    poly->field_5c = kOne;
    poly->field_90 = 0u;
    return self;
}


}  // namespace nfs::render

NFS_BIND_CODE(0x006c0a30, nfs::render::Reset_6c0a30);
NFS_DIAGNOSTIC_CODE(0x006c0a30, nfs::render::Reset_6c0a30);
