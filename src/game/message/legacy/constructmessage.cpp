#include "core/hook.h"
#include "core/original.h"
#include "game/message/legacy/epause.h"
#include "core/original_data/shared/objects.h"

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

}  // namespace

}  // namespace nfs::b15

namespace nfs::message {

// =========================================================== unknown ====

using nfs::b15::At;

// 0x00623A90. Vtable 0x008A7110, fixed size 0x20, three words.
void* NFS_THISCALL Construct_623a90(void* self, void* payload, unsigned second,
                                    unsigned third) {
    auto* const pause = static_cast<EPause*>(self);
    pause->field_8 = payload;
    pause->field_4 = 0x20u;
    pause->field_0 = NFS_AT(rdata_008A70F8, __builtin_offsetof(::nfs::copy::Rdata_008A70F8, field_18));
    pause->field_c = second;
    pause->field_10 = third;
    return self;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00623a90, nfs::message::Construct_623a90);
NFS_DIAGNOSTIC_CODE(0x00623a90, nfs::message::Construct_623a90);
