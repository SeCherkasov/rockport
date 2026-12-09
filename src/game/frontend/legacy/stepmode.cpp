#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/vehicle/camera_mode_availability.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// StepMode, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x005A3850. Steps the number at +0xC one place forward or one place back
// through 0..6, wrapping at both ends, and keeps stepping until 0x00599A50
// says the place it landed on is allowed. A direction that is neither 1 nor -1
// writes the number back untouched, which is what the original does rather
// than returning early.
//
// The two jump tables at 0x005A3918 and 0x005A3934 look like a mapping and are
// not one: all seven entries of each land on a `mov eax, N` with N equal to the
// index. What they really carry is the eighth case, the one the table cannot
// reach -- a number that is out of range asks about 2. That can only happen
// when +0xC came in negative or above six, and the loop walks it back into
// range on its own.
void NFS_THISCALL StepMode_5a3850(void* self, int direction) {
    int place = At<int>(self, 0xc);

    if (direction == 1) {
        for (;;) {
            ++place;
            if (place > 6) { place = 0; }
            const int asked = static_cast<unsigned>(place) <= 6u ? place : 2;
            if (attrib::CameraModeAvailability::IsAllowed(static_cast<unsigned>(asked)) != 0) { break; }
        }
    } else if (direction == -1) {
        for (;;) {
            --place;
            if (place < 0) { place = 6; }
            const int asked = static_cast<unsigned>(place) <= 6u ? place : 2;
            if (attrib::CameraModeAvailability::IsAllowed(static_cast<unsigned>(asked)) != 0) { break; }
        }
    }

    At<int>(self, 0xc) = place;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a3850, nfs::frontend::StepMode_5a3850);
NFS_DIAGNOSTIC_CODE(0x005a3850, nfs::frontend::StepMode_5a3850);
