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
namespace nfs::stl {
}  // namespace nfs::stl



// PushTable, zMain.obj.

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

// The Lua helpers, all cdecl with bare `ret`.
using NewTable63cad0Fn = void* (void* state);                      // 0x0060E2E0

// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63cad0Fn = void*(void* first, void* last, unsigned key);

}  // namespace

// 0x0063CAD0, 159 bytes. Pushes the event as a Lua table: CopHandle is a
// four-byte ISimable userdata holding the handle at +0x10 when that handle
// names a live simulable (pairs 0x0092FEB4, count 0x0092FEBC), nil
// otherwise; Param is the integer at +0x14 as a number (`fild`, narrowed
// by `fstp DWORD`). Cdecl, two stack words, bare `ret`.
void PushTable_63cad0(void* state, void* event) {
    ::nfs::Named<::nfs::lua::PushNewTable_60e2e0Fn>(&::nfs::lua::PushNewTable_60e2e0)(state);
    static_cast<::nfs::lua::ValueStack*>(state)->PushString(reinterpret_cast<const char*>(NFS_AT(rdata_008A7D14)));
    const unsigned handle = At<unsigned>(event, 0x10);
    bool pushed = false;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr && At<void*>(pair, 0x4) != nullptr) {
            void* const data =
                ::nfs::lua::UserDataBindings::AllocateAndPush(static_cast<::nfs::lua::ValueStack*>(state), 4u);
            At<unsigned>(data, 0x0) = At<unsigned>(event, 0x10);
            ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(state), reinterpret_cast<const char*>(NFS_AT(rdata_008A4750)));
            pushed = true;
        }
    }
    if (!pushed) {
        static_cast<::nfs::lua::ValueStack*>(state)->PushNil();
    }
    static_cast<::nfs::lua::ValueStack*>(state)->SetTable(-3);
    static_cast<::nfs::lua::ValueStack*>(state)->PushString(reinterpret_cast<const char*>(NFS_AT(rdata_008A7D0C)));
    volatile float slot = static_cast<float>(At<int>(event, 0x14));
    static_cast<::nfs::lua::ValueStack*>(state)->PushNumberBits(__builtin_bit_cast(unsigned, static_cast<float>(slot)));
    static_cast<::nfs::lua::ValueStack*>(state)->SetTable(-3);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0063cad0, nfs::init::PushTable_63cad0);
NFS_DIAGNOSTIC_CODE(0x0063cad0, nfs::init::PushTable_63cad0);
