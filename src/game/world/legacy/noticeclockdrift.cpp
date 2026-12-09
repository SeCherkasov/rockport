#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/time/published_clock_ticks.h"
#include "core/field.h"
#include "core/fill.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
void* NFS_THISCALL FirstFlagged_735b30(void* self);
}  // namespace nfs::race
namespace nfs::sweep03 {
}  // namespace nfs::sweep03



// NoticeClockDrift, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The x87 keeps everything at stack width until a store rounds it.
inline long double Wide(float value) { return value; }

}  // namespace

// 0x00741BF0. Two clocks are kept beside each other -- 0x00925AE8 counting one
// way and 0x00925B14 the other -- and this notices when they have drifted
// apart by more than half a unit since the last look. A drift wide enough
// reaches for whatever 0x00735B30 finds and tells it so; either way both marks
// are then brought up to date, and they are brought up to date even when the
// drift was small or the marks were never set.
//
// The two guards above it are not one condition: the byte at +0x141 of the
// object 0x0091CF90 leads to lets the work through on its own, and only when
// it is clear does 0x00926064 have to stand in for it.
void NFS_THISCALL NoticeClockDrift_741bf0(void* self) {
    auto* const obj = static_cast<::nfs::net::OnlineManager*>(self);
    void* const owner = NFS_OBJ(bss_0091CF90, .field_00);
    if (At<unsigned char>(owner, 0x141) == 0 &&
        Global<int>(NFS_AT(bss_00926064)) == 0) {
        return;
    }
    if (NFS_OBJ(onlineManagerStorage, .fixed_80.field_85) != 0) {
        return;
    }

    const unsigned markedOther = obj->field_cc;
    if (markedOther != 0 && markedOther != 0x7fffffff) {
        const int sinceOne = static_cast<int>(static_cast<unsigned>(NFS_OBJ(publishedWorldClockTicks)) - obj->field_c8);
        const int sinceOther = static_cast<int>(static_cast<unsigned>(NFS_OBJ(publishedWallClockTicks)) - markedOther);
        const long double one = static_cast<long double>(sinceOne) *
                                Constant(NFS_AT_INT(sharedQuarterMillisecond));
        const long double other = static_cast<long double>(sinceOther) *
                                  Constant(NFS_AT_INT(sharedQuarterMillisecond));
        const long double drift = __builtin_fabsl(one - other);
        if (drift > Constant(NFS_AT_INT(sharedGeneralHalf))) {
            void* const listener =
                ::nfs::Named<void* NFS_THISCALL(void*)>(&::nfs::race::FirstFlagged_735b30)(self);
            if (listener != nullptr) {
                ::nfs::CodeAt<void NFS_THISCALL(void*, int)>(0x00740fa0u)(
                    listener, 1);
            }
        }
    }

    obj->field_cc = static_cast<unsigned>(NFS_OBJ(publishedWallClockTicks));
    __asm__ volatile("" ::: "memory");
    obj->field_c8 = static_cast<unsigned>(NFS_OBJ(publishedWorldClockTicks));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00741bf0, nfs::world::NoticeClockDrift_741bf0);
NFS_DIAGNOSTIC_CODE(0x00741bf0, nfs::world::NoticeClockDrift_741bf0);
