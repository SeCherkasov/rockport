#pragma once

// The three DirectInput data formats the game hands to SetDataFormat.
//
// In the original they are dinput8.lib's own objects, linked in statically:
// c_dfDIJoystick2 at 0x008C152C, c_dfDIMouse2 at 0x008C817C and
// c_dfDIKeyboard at 0x008C8194, each naming its DIOBJECTDATAFORMAT array in
// .text (0x007E7DB0, 0x00860FA0, 0x00861050). mingw's libdinput8 carries the
// same three objects, equal to the original's field for field and GUID for
// GUID: the header, all 431 entries and the value behind every GUID pointer
// were compared on 30 September 2026. So the executable links the
// library's. The callees
// take the format as a plain pointer and never write through it.

extern "C" const struct _DIDATAFORMAT c_dfDIJoystick2;
extern "C" const struct _DIDATAFORMAT c_dfDIMouse2;
extern "C" const struct _DIDATAFORMAT c_dfDIKeyboard;

namespace nfs::input {

inline void* JoystickFormat() {
    return const_cast<_DIDATAFORMAT*>(&c_dfDIJoystick2);
}

inline void* MouseFormat() {
    return const_cast<_DIDATAFORMAT*>(&c_dfDIMouse2);
}

inline void* KeyboardFormat() {
    return const_cast<_DIDATAFORMAT*>(&c_dfDIKeyboard);
}

}  // namespace nfs::input
