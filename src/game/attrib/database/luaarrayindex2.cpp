#include "game/attrib/database/lua_array_argument_text.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/library/argument_validation.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::lua {
}  // namespace nfs::lua



// LuaAttribArrayInfo (see attrib/luaarrayindex.cpp): eight bytes of
// userdata, the object at +0x00 and the key at +0x04.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

constexpr auto kArrayInfoName = NFS_DATA_LOCATION(rdata_008A475C);  // "LuaAttribArrayInfo"

// 0x00615AA0 luaL_checkudata and 0x00619180 luaL_argerror: cdecl, three
// words each.

// 0x006040F0: whether the first object is the parent of the second -- the
// first in eax, the second in esi, nothing on the stack, the answer in al.
// The original reads no ecx, so the thunk may carry the target there. Ours:
// nfs::attrib::IsParentOf_6040f0 behind NFS_TAKE_ESI_EAX_CDECL_R.
NFS_PASS_EAX_ESI_CDECL_R(bool, IsParentOf_61c0f0, (void*, void*),
                         0x006040f0u)

}  // namespace

// 0x0061C0F0, 142 bytes. A Lua C function on two LuaAttribArrayInfo
// arguments (its one caller, 0x0061C180 LuaAttributes::BindAccessors,
// registers it): cdecl, one word, bare `ret`, answers 1. Both arguments are
// checked before either is complained about. It pushes a boolean (kind 1 at
// L->top, +0x8): true when the first object is the parent of the second and
// the two keys match.
int ArrayInfoIsParent_61c0f0(void* state) {
    void* first = ::nfs::lua::UserDataBindings::MatchType(static_cast<::nfs::lua::ValueStack*>(state), 1, Text(NFS_LOCATION_ADDRESS(kArrayInfoName)));
    void* second = ::nfs::lua::UserDataBindings::MatchType(static_cast<::nfs::lua::ValueStack*>(state), 2, Text(NFS_LOCATION_ADDRESS(kArrayInfoName)));
    if (first == nullptr) {
        ::nfs::lua::LibraryArgumentValidation::RejectArgument(static_cast<::nfs::lua::ValueStack*>(state), 1,
                                                      LuaArrayArgumentTypeError());
        // The complaint does not return, and the original reads the
        // userdata below regardless; the branch proves the pointer nought
        // to GCC, which would fold the read away.
        first = ::nfs::Opaque(first);
    }
    if (second == nullptr) {
        ::nfs::lua::LibraryArgumentValidation::RejectArgument(static_cast<::nfs::lua::ValueStack*>(state), 2,
                                                      LuaArrayArgumentTypeError());
        second = ::nfs::Opaque(second);
    }

    const bool same = IsParentOf_61c0f0(At<void*>(first, 0x0),
                                        At<void*>(second, 0x0)) &&
                      At<unsigned>(first, 0x4) == At<unsigned>(second, 0x4);

    unsigned char* const top = At<unsigned char*>(state, 0x8);
    At<unsigned>(top, 0x0) = 1;
    At<unsigned>(top, 0x4) = same ? 1u : 0u;
    At<unsigned char*>(state, 0x8) += 0x8;
    return 1;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0061c0f0, nfs::attrib::ArrayInfoIsParent_61c0f0);
NFS_DIAGNOSTIC_CODE(0x0061c0f0, nfs::attrib::ArrayInfoIsParent_61c0f0);
