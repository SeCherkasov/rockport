#include "game/lua/strings/interned_string.h"
#include "game/attrib/instances/attrib.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::lua {
}  // namespace nfs::lua



// Two bridges from an attribute cursor to the Lua stack. Both are called with
// a small frame -- the state at 0x00, the cursor at 0x08 and the index at
// 0x0C -- and both end by pushing one value and moving the top on by eight.
//
// Where the value comes from is the same three-way choice cursorstores.cpp
// writes out, with one difference at the end: a place that could not be found
// is not a reason to do nothing here, it is a reason to read the shared
// default instead, so something is always pushed.

namespace nfs::attrib {
namespace {

template <class T>
inline T At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

// 0x00613EB0 -- luaS_newlstr(L, text, length): interns a string of that
// length and answers the object. Three arguments, cdecl. Not restored yet.

// The value the frame points at, never null: the cursor's own pointer for
// index nought, the indexed place when it has none, and the shared default of
// that width when neither answers.
inline const void* ValueOf(const void* frame, unsigned size) {
    EntryCursor* const cursor = At<EntryCursor*>(frame, 0x08);
    const int index = At<int>(frame, 0x0c);

    void* place = cursor->value;
    if (place == nullptr) {
        place = CursorGetValuePtr(cursor, index);
    } else if (index != 0) {
        place = nullptr;
    }
    if (place == nullptr) {
        place = DefaultValuePtr(size);
    }
    return place;
}

}  // namespace

// 0x60A3D0
//
// Pushes the attribute's eight bytes as a number.
//
// Those eight bytes are UNSIGNED, and the original says so in the long way
// MSVC 7.1 said it before x86 had an instruction for the job: the top bit is
// split off (0x0060A40A and 0x0060A419), the rest is loaded with `fild` as a
// non-negative sixty-four-bit integer, the bit alone is loaded the same way --
// which makes it minus two to the sixty-third -- negated by `fchs`, and the
// two are added. The sum is the unsigned value, exact on the register stack,
// and `fstp DWORD PTR [ecx+0x4]` rounds it to four bytes once. A cast from an
// unsigned sixty-four-bit integer reaches the same bits by the same single
// rounding.
//
// The type word three goes down before the number, and the top is re-read from
// the state afterwards rather than kept from before the push.
void PushNumberFromCursor_60a3d0(const void* frame) {
    const void* const value = ValueOf(frame, 8);
    unsigned long long number;
    __builtin_memcpy(&number, value, sizeof number);

    void* const state = At<void*>(frame, 0x00);
    unsigned char* const top = At<unsigned char*>(state, 0x08);

    StoreWord(top, 0x00, 3u);
    StoreWord(top, 0x04, static_cast<float>(number));

    StoreWord(state, 0x08, At<unsigned char*>(state, 0x08) + 8);
}

// 0x618CE0
//
// Pushes the attribute's single byte as a string one character long -- or as
// the empty string, when that byte is nought.
//
// The original builds a two-byte buffer, puts the byte in the first and a
// nought in the second, and then walks it to find the length (0x00618D21
// through 0x00618D26). That walk has exactly two answers, one and nought, and
// is written here as the test it is: there is no strlen next to the game to
// call, and a loop over two bytes would be turned into one anyway.
//
// The type word four goes down before the call, into the top as it stood at
// 0x00618D28; the string object goes into the same place afterwards, and only
// then is the top re-read and moved on.
void PushCharFromCursor_618ce0(const void* frame) {
    const void* const value = ValueOf(frame, 1);
    const char character = *static_cast<const char*>(value);
    const char text[2] = {character, '\0'};
    const unsigned length = character != '\0' ? 1u : 0u;

    void* const state = At<void*>(frame, 0x00);
    unsigned char* const top = At<unsigned char*>(state, 0x08);

    StoreWord(top, 0x00, 4u);
    void* const interned =
        ::nfs::lua::InternedString::Intern(static_cast<::nfs::lua::ValueStack*>(state), text, length);
    StoreWord(top, 0x04, interned);

    StoreWord(state, 0x08, At<unsigned char*>(state, 0x08) + 8);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0060a3d0, nfs::attrib::PushNumberFromCursor_60a3d0);
NFS_DIAGNOSTIC_CODE(0x0060a3d0, nfs::attrib::PushNumberFromCursor_60a3d0);
NFS_BIND_CODE(0x00618ce0, nfs::attrib::PushCharFromCursor_618ce0);
NFS_DIAGNOSTIC_CODE(0x00618ce0, nfs::attrib::PushCharFromCursor_618ce0);
