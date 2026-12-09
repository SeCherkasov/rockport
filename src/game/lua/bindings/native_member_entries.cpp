#include "game/lua/bindings/native_bindings.h"

#include "game/lua/bindings/binding_arguments.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua::bindings {
namespace {

// MSVC member target: code entry and the adjustment applied to the receiver.
struct Method {
    void* entry;
    int delta;
};
static_assert(sizeof(Method) == 8);
static_assert(offsetof(Method, entry) == 0);
static_assert(offsetof(Method, delta) == 4);

void* Receiver(const Method* method, void* object) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(object) +
                                   static_cast<unsigned>(method->delta));
}

}  // namespace

// 0x00610450 -- native Lua callback entry.
int BooleanFromSimulationMember(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    const Method* const method = static_cast<const Method*>(arguments.Function());
    void* const simable = arguments.SimulationObject(0);
    using Fn = unsigned char NFS_THISCALL(void*);
    const unsigned char answer =
        reinterpret_cast<Fn*>(method->entry)(Receiver(method, simable));
    return arguments.ReturnBoolean(answer);
}

// 0x0060d4a0 -- native Lua callback entry.
int CallMemberWithTwoObjects(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    const Method* const method = static_cast<const Method*>(arguments.Function());
    void* const object = arguments.Object(0);
    void* const first = arguments.Object(1);
    void* const second = arguments.Object(2);
    using Fn = void NFS_THISCALL(void*, void*, void*);
    reinterpret_cast<Fn*>(method->entry)(Receiver(method, object), first,
                                         second);
    return 0;
}

// 0x0060d1e0 -- native Lua callback entry.
int CallMember(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    const Method* const method = static_cast<const Method*>(arguments.Function());
    void* const object = arguments.Object(0);
    using Fn = void NFS_THISCALL(void*);
    reinterpret_cast<Fn*>(method->entry)(Receiver(method, object));
    return 0;
}

// 0x0060d260 -- native Lua callback entry.
int CallMemberWithObject(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    const Method* const method = static_cast<const Method*>(arguments.Function());
    void* const object = arguments.Object(0);
    void* const argument = arguments.Object(1);
    using Fn = void NFS_THISCALL(void*, void*);
    reinterpret_cast<Fn*>(method->entry)(Receiver(method, object), argument);
    return 0;
}

// 0x006103c0 -- native Lua callback entry.
int CallMemberWithNumber(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    const Method* const method = static_cast<const Method*>(arguments.Function());
    void* const object = arguments.Object(0);
    const float value = arguments.Number(1);
    using Fn = void NFS_THISCALL(void*, float);
    reinterpret_cast<Fn*>(method->entry)(Receiver(method, object), value);
    return 0;
}

// 0x0060d310 -- native Lua callback entry.
int CallMemberWithBoolean(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    const Method* const method = static_cast<const Method*>(arguments.Function());
    void* const object = arguments.Object(0);
    const unsigned flag = arguments.Boolean(1);
    using Fn = void NFS_THISCALL(void*, unsigned);
    reinterpret_cast<Fn*>(method->entry)(Receiver(method, object), flag);
    return 0;
}

}  // namespace nfs::lua::bindings

NFS_BIND_CODE(0x00610450, nfs::lua::bindings::BooleanFromSimulationMember);
NFS_DIAGNOSTIC_CODE(0x00610450, nfs::lua::bindings::BooleanFromSimulationMember);
NFS_BIND_CODE(0x0060d4a0, nfs::lua::bindings::CallMemberWithTwoObjects);
NFS_DIAGNOSTIC_CODE(0x0060d4a0, nfs::lua::bindings::CallMemberWithTwoObjects);
NFS_BIND_CODE(0x0060d1e0, nfs::lua::bindings::CallMember);
NFS_DIAGNOSTIC_CODE(0x0060d1e0, nfs::lua::bindings::CallMember);
NFS_BIND_CODE(0x0060d260, nfs::lua::bindings::CallMemberWithObject);
NFS_DIAGNOSTIC_CODE(0x0060d260, nfs::lua::bindings::CallMemberWithObject);
NFS_BIND_CODE(0x006103c0, nfs::lua::bindings::CallMemberWithNumber);
NFS_DIAGNOSTIC_CODE(0x006103c0, nfs::lua::bindings::CallMemberWithNumber);
NFS_BIND_CODE(0x0060d310, nfs::lua::bindings::CallMemberWithBoolean);
NFS_DIAGNOSTIC_CODE(0x0060d310, nfs::lua::bindings::CallMemberWithBoolean);
