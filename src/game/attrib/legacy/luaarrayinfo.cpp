#include "game/lua/values/object_associations.h"
#include "game/lua/bindings/user_data_bindings.h"
// 0x00618DD0 -- what one attribute of a walk hands back to Lua.

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* NFS_THISCALL HeadOrNull_452d00(void* self);
}  // namespace nfs::attrib



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x00452D00 -- ours, as nfs::attrib::HeadOrNull_452d00: the key of the
// entry a cursor stands on.
using EntryKeyFn = void* NFS_THISCALL(void* cursor);

// 0x00457380: the sixteen-byte
// field description of that key. Bit 0 of its byte at +0x0E says the field is
// an array.

// 0x00614F10 and 0x006189D0 -- cdecl, two arguments each, bare `ret`: eight
// bytes of fresh userdata on the Lua stack, and the metatable of a name put
// on what is at the top of it.

// 0x00612BB0 -- thiscall, eight bytes of stack arguments, `ret 0x8`: a
// lookup in the tree at +0x04 of this object. MSVC hands the answer back
// through a buffer the caller names, so the first argument is where the found
// node goes and the second is the key, by reference. The original lets both
// of them be its own argument slots, which are dead by then.
using FindNodeFn = void NFS_THISCALL(void* tree, void** found,
                                     const unsigned* key);

// The handler a found node carries, called with the request and nothing else.
using HandlerFn = void(void* request);

// 0x008A475C.
constexpr auto kArrayInfoName = NFS_DATA_LOCATION(rdata_008A475C);

// The request: the Lua state at +0x00, the object at +0x04, the cursor at
// +0x08.
constexpr unsigned kLuaAt = 0x0u;
constexpr unsigned kObjectAt = 0x4u;
constexpr unsigned kCursorAt = 0x8u;

// Nothing to hand back: a nought written where the Lua stack's top points and
// the top moved on by one eight-byte slot.
void PushNothing(void* request) {
    void* const lua = At<void*>(request, kLuaAt);
    unsigned char* const top = At<unsigned char*>(lua, 0x8);
    At<unsigned>(top, 0x0) = 0;
    At<unsigned char*>(lua, 0x8) = top + 8;
}

}  // namespace

// 0x00618DD0, thiscall with eight bytes of stack arguments, `ret 0x8`.
//
// A cursor standing on nothing hands back nothing. Otherwise the field the
// cursor's key names decides: an array field, asked for without the flag,
// becomes eight bytes of userdata carrying the object and the key, wearing
// the "LuaAttribArrayInfo" metatable.
//
// Everything else is looked up by the value's type in the tree this object
// carries at +0x04, whose end is the node at +0x08. A type the tree does not
// hold hands back nothing; one it holds whose handler is absent hands back
// nothing either, and quietly -- the original returns without touching the
// Lua stack at all (0x00618E82), which is not the same thing as the nought
// the other two paths write.
//
// The key of the entry is asked for twice (0x00618DEB and 0x00618E1D), and
// the cursor re-read out of the request in between; that is the original's
// order, and between the two stands the allocation, which is Lua's to move
// things with.
void NFS_THISCALL PushAttributeInfo_618dd0(void* self, void* request,
                                           unsigned char plain) {
    void* const cursor = At<void*>(request, kCursorAt);
    if (!CursorHasEntry(static_cast<EntryCursor*>(cursor))) {
        PushNothing(request);
        return;
    }

    void* const key = ::nfs::Named<EntryKeyFn>(&::nfs::attrib::HeadOrNull_452d00)(cursor);
    ClassFieldDesc* const field = At<Class*>(self, 0x0)->FindFieldAtOrAfter(
        reinterpret_cast<unsigned>(key));

    if ((At<unsigned char>(field, 0xe) & 1u) != 0 && plain == 0) {
        void* const info = ::nfs::lua::UserDataBindings::AllocateAndPush(static_cast<::nfs::lua::ValueStack*>(At<void*>(request, kLuaAt)), 8u);
        At<void*>(info, 0x0) = At<void*>(request, kObjectAt);
        At<void*>(info, 0x4) = ::nfs::Named<EntryKeyFn>(&::nfs::attrib::HeadOrNull_452d00)(
            At<void*>(request, kCursorAt));
        ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(At<void*>(request, kLuaAt)), Text(NFS_LOCATION_ADDRESS(kArrayInfoName)));
        return;
    }

    const unsigned type =
        CursorGetTypeKey(static_cast<EntryCursor*>(cursor));
    void* found = nullptr;
    ::nfs::CodeAt<FindNodeFn>(0x00612bb0u)(
        static_cast<unsigned char*>(self) + 4, &found, &type);

    if (found == At<void*>(self, 0x8)) {
        PushNothing(request);
        return;
    }

    HandlerFn* const handler =
        reinterpret_cast<HandlerFn*>(At<void*>(found, 0x10));
    if (handler == nullptr) {
        return;
    }
    handler(request);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00618dd0, nfs::attrib::PushAttributeInfo_618dd0);
NFS_DIAGNOSTIC_CODE(0x00618dd0, nfs::attrib::PushAttributeInfo_618dd0);
