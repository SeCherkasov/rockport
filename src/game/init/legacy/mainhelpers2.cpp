#include "game/attrib/instances/default_value.h"
#include "game/message/events/arena_storage.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/state/value_stack.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl


// Apply, Ask, Bind, Drain and others, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

}  // namespace nfs::init

namespace nfs::init {
// 0x00628FA0, 22 bytes. Ring entry `back` steps behind the head: i =
// [+0x4] - back, wrapped by the capacity [+0xC] when negative (`jns`);
// answers self + 0x10 + 12 * i. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Entry_628fa0(void* self, int back) {
    int index = At<int>(self, 0x4) - back;
    if (index < 0) {
        index += At<int>(self, 0xc);
    }
    return static_cast<unsigned char*>(self) + 0x10 + 12 * index;
}

}  // namespace nfs::init

namespace nfs::init {
namespace {// 0x00454C30, Attrib_CursorGetValuePtr: thiscall, one stack word, `ret 0x4`.
using Value629c90Fn = void* NFS_THISCALL(void* self, unsigned key);

}  // namespace

// 0x00629C90, 41 bytes. Value lookup with a default: with a fixed value
// at +0xC, that value for key 0 and the default 0x009205E0 for any other
// key; without one, Attrib_CursorGetValuePtr (0x00454C30) on self, and
// the default when it answers null. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Value_629c90(void* self, unsigned key) {
    void* found = At<void*>(self, 0xc);
    if (found != nullptr) {
        if (key != 0u) {
            return reinterpret_cast<void*>(NFS_AT(defaultAttributeValueStorage));
        }
    } else {
        found = ::nfs::CodeAt<Value629c90Fn>(0x00454c30u)(self, key);
    }
    if (found == nullptr) {
        return reinterpret_cast<void*>(NFS_AT(defaultAttributeValueStorage));
    }
    return found;
}

}  // namespace nfs::init

namespace nfs::init {
namespace {
// The arena cursor is advanced whatever it held and only then is the old
// value tested, as every MakeEvent callback of zMain does.
unsigned Reserve_6233d0(unsigned size) {
    const unsigned cursor = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = cursor + size;
    return cursor;
}

}  // namespace

// 0x00630A20, 97 bytes. With two values on the Lua stack a 0x10 record is
// taken from the arena and filled in place: vtable 0x008A73C8, size 0x10,
// +0x8 the text at 1 (0x00614D10), +0xC the number at 2 (0x0060B060, read
// first and narrowed by `fstp DWORD` at 0x00630A52). Cdecl, one stack
// word, bare `ret`; answers 0.
int Bind_630a20(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    const unsigned address = Reserve_6233d0(0x10u);
    if (address != 0u) {
        void* const entry = reinterpret_cast<void*>(address);
        volatile float slot =
            static_cast<::nfs::lua::ValueStack*>(state)->Number(2);
        At<unsigned>(entry, 0x8) =
            reinterpret_cast<unsigned>(::nfs::lua::ScalarTextConversion::Text(
                static_cast<::nfs::lua::ValueStack*>(state), 1));
        const float number = slot;
        At<unsigned>(entry, 0x4) = 0x10u;
        At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A73B8, __builtin_offsetof(::nfs::copy::Rdata_008A73B8, field_10));
        At<float>(entry, 0xc) = number;
    }
    return 0;
}

}  // namespace nfs::init

namespace nfs::init {
// 0x00631710, 97 bytes. The same as 0x00630A20 with vtable 0x008A7560.
// Cdecl, one stack word, bare `ret`; answers 0.
int Bind_631710(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    const unsigned address = Reserve_6233d0(0x10u);
    if (address != 0u) {
        void* const entry = reinterpret_cast<void*>(address);
        volatile float slot =
            static_cast<::nfs::lua::ValueStack*>(state)->Number(2);
        At<unsigned>(entry, 0x8) =
            reinterpret_cast<unsigned>(::nfs::lua::ScalarTextConversion::Text(
                static_cast<::nfs::lua::ValueStack*>(state), 1));
        const float number = slot;
        At<unsigned>(entry, 0x4) = 0x10u;
        At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A7554, __builtin_offsetof(::nfs::copy::Rdata_008A7554, field_0C));
        At<float>(entry, 0xc) = number;
    }
    return 0;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00628fa0, nfs::init::Entry_628fa0);
NFS_DIAGNOSTIC_CODE(0x00628fa0, nfs::init::Entry_628fa0);
NFS_BIND_CODE(0x00629c90, nfs::init::Value_629c90);
NFS_DIAGNOSTIC_CODE(0x00629c90, nfs::init::Value_629c90);
NFS_BIND_CODE(0x00630a20, nfs::init::Bind_630a20);
NFS_DIAGNOSTIC_CODE(0x00630a20, nfs::init::Bind_630a20);
NFS_BIND_CODE(0x00631710, nfs::init::Bind_631710);
NFS_DIAGNOSTIC_CODE(0x00631710, nfs::init::Bind_631710);
