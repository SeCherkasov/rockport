#include "game/input/devices/native_guid.h"

namespace nfs::input {

bool NativeGuid::Equals(const volatile NativeGuid& other) const volatile {
    for (unsigned index = 0; index != 4u; ++index) {
        const volatile unsigned first = words[index];
        const unsigned second = other.words[index];
        if (first != second) {
            return false;
        }
    }
    return true;
}

}  // namespace nfs::input
