#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/rideinfo.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

}  // namespace
}  // namespace nfs::frontend



// A RideInfo::Init front. RideInfo::Init 0x00739A70 is called mostly from
// the front end (garage, car database, splash screen).

namespace nfs::frontend {

// 0x007A17B0, 33 bytes. RideInfo::Initialize at 0x00739A70 (thiscall, four
// stack words, `ret 0x10`) on this with the first word, 0
// in place of the second, then the third and the fourth words as they
// came; answers this. thiscall, four stack words, `ret 0x10`.
void* NFS_THISCALL Init_7a17b0(void* self, unsigned handle,
                               unsigned /*unused*/, unsigned first,
                               unsigned second) {
    RideInfo::Initialize(static_cast<RideInfo*>(self), handle, 0,
                         static_cast<unsigned char>(first),
                         static_cast<unsigned char>(second));
    return self;
}

__attribute__((optimize("no-tree-loop-distribute-patterns")))
void NFS_THISCALL RideInfo::Initialize(
    RideInfo* self, unsigned handle, int mode, unsigned char firstFlag,
    unsigned char secondFlag) {
    auto* const ride = self;
    ride->field_0 = handle;
    ride->field_4 = 0;
    ride->field_5 = firstFlag;
    ride->field_6 = secondFlag;
    ride->field_7 = 0;
    ride->field_3c = 0;
    ride->field_304 = 0;
    ride->field_308 = mode;
    ride->field_30c = 0;

    const unsigned span = *reinterpret_cast<const unsigned*>(NFS_AT(data_00901880)) -
                          *reinterpret_cast<const unsigned*>(NFS_AT(data_009017F8));
    At<unsigned>(self, 0x08) = span;
    ride->field_1c = span + 1;
    ride->field_c = 4;
    At<unsigned>(self, 0x10) = 0;
    ride->field_14 = 4;
    ride->field_18 = 1;
    ride->field_20 = 2;
    ride->field_24 = 1;
    ride->field_28 = 3;
    ride->field_2c = 1;
    ride->field_30 = 4;
    ride->field_34 = 4;
    ride->field_38 = 2;
    if (mode == 6) {
        At<unsigned>(self, 0x08) = 0;
        ride->field_c = 0;
        ride->field_28 = 0;
        ride->field_30c = 2;
    }

    unsigned* const zeroed = &At<unsigned>(self, 0x48);
    for (unsigned index = 0; index < 0x8b; ++index) {
        zeroed[index] = 0;
    }
    unsigned char* const ones = &At<unsigned char>(self, 0x274);
    for (unsigned index = 0; index < 0x8b; ++index) {
        ones[index] = 1;
    }
    At<unsigned>(self, 0x300) = 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00739a70, nfs::frontend::RideInfo::Initialize);
NFS_DIAGNOSTIC_CODE(0x00739a70, nfs::frontend::RideInfo::Initialize);
NFS_BIND_CODE(0x007a17b0, nfs::frontend::Init_7a17b0);
NFS_DIAGNOSTIC_CODE(0x007a17b0, nfs::frontend::Init_7a17b0);
