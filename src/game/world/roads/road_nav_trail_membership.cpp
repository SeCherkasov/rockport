#include "game/world/roads/wroadnav.h"
#include "core/hook.h"

namespace nfs::world {
namespace {

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

// Original 0x007700B0: two stack words, bool in AL, RET8, native4.
// Borrow the attached trail for the complete scan. The header counts used
// to choose the signed-remainder policy stay held; the loop bound is read
// again after each miss. Zero divisors retain their original fault policy.
bool NFS_THISCALL WRoadNav::IsSegmentInCookieTrail(
    const WRoadNav* self, int wanted, unsigned char flag) {
    const auto* const nav = self;
    const char* const table = At<const char*>(self, 8);
    if (table == nullptr) {
        return false;
    }
    int i = flag != 0 ? 0 : nav->field_4;
    if (i >= *reinterpret_cast<const int*>(table)) {
        return false;
    }

    const int first = *reinterpret_cast<const int*>(table);
    const int second = *reinterpret_cast<const int*>(table + 8);
    for (;;) {
        int k;
        if (first < second) {
            k = i % first;
        } else {
            k = (*reinterpret_cast<const int*>(table + 4) + i + 1) % second;
        }
        const unsigned word =
            *reinterpret_cast<const unsigned short*>(table + 0x4e + k * 64) &
            0x7fffu;
        if (static_cast<unsigned>(wanted) == word) {
            return true;
        }
        ++i;
        if (i >= *reinterpret_cast<const int*>(table)) {
            return false;
        }
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007700b0, nfs::world::WRoadNav::IsSegmentInCookieTrail);
NFS_DIAGNOSTIC_CODE(0x007700b0, nfs::world::WRoadNav::IsSegmentInCookieTrail);
