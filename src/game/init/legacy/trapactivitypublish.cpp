#include "game/lua/values/object_associations.h"
#include "game/sim/bound_interface_registry.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/state/value_stack.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
void* PushNewTable_60e2e0(void* state);;
using PushNewTable_60e2e0Fn = void*(void* state);;
}  // namespace nfs::lua
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep09 {
void* NFS_THISCALL LookupGlobalRegistry_5e29e0(void* self);
}  // namespace nfs::sweep09



// Publish, zMain.obj.

// zMain.obj: the Lua table of MNotifySpeedTrap (the handler of event
// 0x00642890): TrapActivity, Racer and SpeedKmh.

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

using Open63c590Fn = void* (void* state);
using Instance63c590Fn = void* NFS_THISCALL(void* reference);
using Search63c590Fn = void*(void* first, void* last, unsigned key);

}  // namespace

// 0x0063C590, 227 bytes. The twin of 0x0063C4A0 under other names: a new
// table (0x0060E2E0) gets "TrapActivity": the runtime instance of the
// reference at +0x10 (0x005E29E0) as a GRuntimeInstance userdata, or nil;
// "Racer": the handle at +0x14 as an ISimable userdata when it names a
// simulable (0x0092FEB4, 0x0092FEBC pairs), or nil; "SpeedKmh": the word at
// +0x18, which is already a float (`mov edx,[ebx+0x18]` at 0x0063C65A, no
// trip through the coprocessor). Every field is settled with index -3
// (0x0060E370). Cdecl, two stack words, bare `ret`.
void Publish_63c590(void* state, void* record) {
    ::nfs::Named<::nfs::lua::PushNewTable_60e2e0Fn>(&::nfs::lua::PushNewTable_60e2e0)(state);
    static_cast<::nfs::lua::ValueStack*>(state)->PushString(reinterpret_cast<const char*>(NFS_AT(rdata_008A7CF4)));
    void* const instance = ::nfs::Named<Instance63c590Fn>(&::nfs::sweep09::LookupGlobalRegistry_5e29e0)(
        static_cast<unsigned char*>(record) + 0x10);
    if (instance != nullptr) {
        *static_cast<void**>(
            ::nfs::lua::UserDataBindings::AllocateAndPush(static_cast<::nfs::lua::ValueStack*>(state), 4u)) = instance;
        ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(state), reinterpret_cast<const char*>(NFS_AT(rdata_008A3A3C)));
    } else {
        static_cast<::nfs::lua::ValueStack*>(state)->PushNil();
    }
    static_cast<::nfs::lua::ValueStack*>(state)->SetTable(-3);

    static_cast<::nfs::lua::ValueStack*>(state)->PushString(reinterpret_cast<const char*>(NFS_AT(rdata_008A7C18)));
    const unsigned handle = At<unsigned>(record, 0x14);
    bool found = false;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        found = pair != nullptr && At<void*>(pair, 0x4) != nullptr;
    }
    if (found) {
        *static_cast<unsigned*>(
            ::nfs::lua::UserDataBindings::AllocateAndPush(static_cast<::nfs::lua::ValueStack*>(state), 4u)) =
            At<unsigned>(record, 0x14);
        ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(state), reinterpret_cast<const char*>(NFS_AT(rdata_008A4750)));
    } else {
        static_cast<::nfs::lua::ValueStack*>(state)->PushNil();
    }
    static_cast<::nfs::lua::ValueStack*>(state)->SetTable(-3);

    static_cast<::nfs::lua::ValueStack*>(state)->PushString(reinterpret_cast<const char*>(NFS_AT(rdata_008A7CE8)));
    static_cast<::nfs::lua::ValueStack*>(state)->PushNumberBits(At<unsigned>(record, 0x18));
    static_cast<::nfs::lua::ValueStack*>(state)->SetTable(-3);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0063c590, nfs::init::Publish_63c590);
NFS_DIAGNOSTIC_CODE(0x0063c590, nfs::init::Publish_63c590);
