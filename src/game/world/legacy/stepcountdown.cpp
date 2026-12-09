#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// StepCountdown, zMisc.obj.

namespace nfs::world {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }


}  // namespace

// 0x00654870, `ret 0x4` -- thiscall, one stack float.
//
// The counter at +0x00 is in units of 1/4000 of a second; the constant at
// 0x00893718 is 4000.0. Two values are not counters but states and are left
// alone: zero is "finished" and 0x7FFFFFFF is "never finishes". The answer is
// whether the countdown is still one, which is why the cell is read a second
// time after the subtraction -- the clamp above may have just written zero
// into it.
int NFS_THISCALL StepCountdown_654870(void* self, float seconds) {
    if (At<int>(self, 0x0) == 0) {
        return 0;
    }

    if (At<int>(self, 0x0) != 0x7fffffff) {
        const int left = At<int>(self, 0x0) -
                         ::nfs::math::IntegerConversion::ToInt32(Wide(seconds) *
                                            Constant(NFS_AT(sharedFloat4000)));
        At<int>(self, 0x0) = left;
        if (left < 0) {
            At<int>(self, 0x0) = 0;
            return 0;
        }
    }

    const int left = At<int>(self, 0x0);
    if (left == 0 || left == 0x7fffffff) {
        return 0;
    }
    return 1;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00654870, nfs::world::StepCountdown_654870);
NFS_DIAGNOSTIC_CODE(0x00654870, nfs::world::StepCountdown_654870);
