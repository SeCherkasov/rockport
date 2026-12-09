#include "game/lua/bindings/native_bindings.h"

#include "game/lua/bindings/binding_arguments.h"
#include "core/hook.h"

namespace nfs::lua::bindings {

// 0x00610d10 -- native Lua callback entry.
int BooleanFromSimulationObject(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const simable = arguments.SimulationObject(0);
    const unsigned char answer =
        reinterpret_cast<unsigned char (*)(void*)>(function)(simable);
    return arguments.ReturnBoolean(answer);
}

// 0x0060d040 -- native Lua callback entry.
int BooleanFromProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    const unsigned char answer =
        reinterpret_cast<unsigned char (*)()>(arguments.Function())();
    return arguments.ReturnBoolean(answer);
}

// 0x0061b7e0 -- native Lua callback entry.
int SimulationObjectFromInteger(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const int value = arguments.Integer(0);
    void* const answer = reinterpret_cast<void* (*)(int)>(function)(value);
    return PushSimulationObjectResult(static_cast<ValueStack*>(state), answer);
}

// 0x0060d410 -- native Lua callback entry.
int BooleanFromObject(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const object = arguments.Object(0);
    const unsigned char answer =
        reinterpret_cast<unsigned char (*)(void*)>(function)(object);
    return arguments.ReturnBoolean(answer);
}

// 0x00610500 -- native Lua callback entry.
int IntegerFromInteger(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const int value = arguments.Integer(0);
    const int answer = reinterpret_cast<int (*)(int)>(function)(value);
    return arguments.ReturnInteger(answer);
}

// 0x00610ca0 -- native Lua callback entry.
int BooleanFromInteger(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const int value = arguments.Integer(0);
    const unsigned char answer =
        reinterpret_cast<unsigned char (*)(int)>(function)(value);
    return arguments.ReturnBoolean(answer);
}

// 0x00610fa0 -- native Lua callback entry.
int IntegerFromSimulationObjectAndInteger(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const simable = arguments.SimulationObject(0);
    const int value = arguments.Integer(1);
    const int answer =
        reinterpret_cast<int (*)(void*, int)>(function)(simable, value);
    return arguments.ReturnInteger(answer);
}

// 0x00610b30 -- native Lua callback entry.
int IntegerFromSimulationObject(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const simable = arguments.SimulationObject(0);
    const int answer = reinterpret_cast<int (*)(void*)>(function)(simable);
    return arguments.ReturnInteger(answer);
}

// 0x0060d180 -- native Lua callback entry.
int IntegerFromProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    const int answer = reinterpret_cast<int (*)()>(arguments.Function())();
    return arguments.ReturnInteger(answer);
}

// 0x0061b840 -- native Lua callback entry.
int RuntimeInstanceFromInteger(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const int value = arguments.Integer(0);
    void* const answer = reinterpret_cast<void* (*)(int)>(function)(value);
    return PushRuntimeInstanceResult(static_cast<ValueStack*>(state), answer);
}

// 0x00610dc0 -- native Lua callback entry.
int NumberFromSimulationObjectAndObject(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const simable = arguments.SimulationObject(0);
    void* const object = arguments.Object(1);
    const long double answer =
        reinterpret_cast<long double (*)(void*, void*)>(function)(simable, object);
    return arguments.ReturnNumber(answer);
}

// 0x00610be0 -- native Lua callback entry.
int NumberFromSimulationObject(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const simable = arguments.SimulationObject(0);
    const long double answer = reinterpret_cast<long double (*)(void*)>(function)(simable);
    return arguments.ReturnNumber(answer);
}

// 0x0060d120 -- native Lua callback entry.
int NumberFromProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    const long double answer = reinterpret_cast<long double (*)()>(arguments.Function())();
    return arguments.ReturnNumber(answer);
}

}  // namespace nfs::lua::bindings

NFS_BIND_CODE(0x00610d10, nfs::lua::bindings::BooleanFromSimulationObject);
NFS_DIAGNOSTIC_CODE(0x00610d10, nfs::lua::bindings::BooleanFromSimulationObject);
NFS_BIND_CODE(0x0060d040, nfs::lua::bindings::BooleanFromProcedure);
NFS_DIAGNOSTIC_CODE(0x0060d040, nfs::lua::bindings::BooleanFromProcedure);
NFS_BIND_CODE(0x0061b7e0, nfs::lua::bindings::SimulationObjectFromInteger);
NFS_DIAGNOSTIC_CODE(0x0061b7e0, nfs::lua::bindings::SimulationObjectFromInteger);
NFS_BIND_CODE(0x0060d410, nfs::lua::bindings::BooleanFromObject);
NFS_DIAGNOSTIC_CODE(0x0060d410, nfs::lua::bindings::BooleanFromObject);
NFS_BIND_CODE(0x00610500, nfs::lua::bindings::IntegerFromInteger);
NFS_DIAGNOSTIC_CODE(0x00610500, nfs::lua::bindings::IntegerFromInteger);
NFS_BIND_CODE(0x00610ca0, nfs::lua::bindings::BooleanFromInteger);
NFS_DIAGNOSTIC_CODE(0x00610ca0, nfs::lua::bindings::BooleanFromInteger);
NFS_BIND_CODE(0x00610fa0, nfs::lua::bindings::IntegerFromSimulationObjectAndInteger);
NFS_DIAGNOSTIC_CODE(0x00610fa0, nfs::lua::bindings::IntegerFromSimulationObjectAndInteger);
NFS_BIND_CODE(0x00610b30, nfs::lua::bindings::IntegerFromSimulationObject);
NFS_DIAGNOSTIC_CODE(0x00610b30, nfs::lua::bindings::IntegerFromSimulationObject);
NFS_BIND_CODE(0x0060d180, nfs::lua::bindings::IntegerFromProcedure);
NFS_DIAGNOSTIC_CODE(0x0060d180, nfs::lua::bindings::IntegerFromProcedure);
NFS_BIND_CODE(0x0061b840, nfs::lua::bindings::RuntimeInstanceFromInteger);
NFS_DIAGNOSTIC_CODE(0x0061b840, nfs::lua::bindings::RuntimeInstanceFromInteger);
NFS_BIND_CODE(0x00610dc0, nfs::lua::bindings::NumberFromSimulationObjectAndObject);
NFS_DIAGNOSTIC_CODE(0x00610dc0, nfs::lua::bindings::NumberFromSimulationObjectAndObject);
NFS_BIND_CODE(0x00610be0, nfs::lua::bindings::NumberFromSimulationObject);
NFS_DIAGNOSTIC_CODE(0x00610be0, nfs::lua::bindings::NumberFromSimulationObject);
NFS_BIND_CODE(0x0060d120, nfs::lua::bindings::NumberFromProcedure);
NFS_DIAGNOSTIC_CODE(0x0060d120, nfs::lua::bindings::NumberFromProcedure);
