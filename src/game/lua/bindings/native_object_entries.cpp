#include "game/lua/bindings/native_bindings.h"

#include "game/lua/bindings/binding_arguments.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua::bindings {

// 0x0061b410 -- native Lua callback entry.
int CallObjectTwoTextsIntegerTwoTextsProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const object = arguments.Object(0);
    const char* const first = arguments.Text(1);
    const char* const second = arguments.Text(2);
    const int value = arguments.Integer(3);
    const char* const third = arguments.Text(4);
    const char* const fourth = arguments.Text(5);
    reinterpret_cast<void (*)(void*, const char*, const char*, int,
                              const char*, const char*)>(function)(
        object, first, second, value, third, fourth);
    return 0;
}

// 0x0061b6d0 -- native Lua callback entry.
int CallObjectTextTwoBooleansProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const object = arguments.Object(0);
    const char* const text = arguments.Text(1);
    const unsigned first = arguments.Boolean(2);
    const unsigned second = arguments.Boolean(3);
    reinterpret_cast<void (*)(void*, const char*, unsigned, unsigned)>(
        function)(object, text, first, second);
    return 0;
}

// 0x00610720 -- native Lua callback entry.
int CallObjectSimulationObjectIntegerProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const object = arguments.Object(0);
    void* const simable = arguments.SimulationObject(1);
    const int value = arguments.Integer(2);
    reinterpret_cast<void (*)(void*, void*, int)>(function)(object, simable,
                                                            value);
    return 0;
}

// 0x006109a0 -- native Lua callback entry.
int CallObjectTwoNumbersProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const object = arguments.Object(0);
    const float first = arguments.Number(1);
    const float second = arguments.Number(2);
    reinterpret_cast<void (*)(void*, float, float)>(function)(object, first,
                                                              second);
    return 0;
}

// 0x0061b620 -- native Lua callback entry.
int CallObjectTextProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const object = arguments.Object(0);
    const char* const text = arguments.Text(1);
    reinterpret_cast<void (*)(void*, const char*)>(function)(object, text);
    return 0;
}

// 0x0060cfd0 -- native Lua callback entry.
int CallObjectProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const object = arguments.Object(0);
    reinterpret_cast<void (*)(void*)>(function)(object);
    return 0;
}

// 0x00610620 -- native Lua callback entry.
int CallIntegerObjectProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const int value = arguments.Integer(0);
    void* const object = arguments.Object(1);
    reinterpret_cast<void (*)(int, void*)>(function)(value, object);
    return 0;
}

// 0x006107f0 -- native Lua callback entry.
int CallTwoObjectsSimulationObjectNumberProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const first = arguments.Object(0);
    void* const second = arguments.Object(1);
    void* const simable = arguments.SimulationObject(2);
    const float value = arguments.Number(3);
    reinterpret_cast<void (*)(void*, void*, void*, float)>(function)(
        first, second, simable, value);
    return 0;
}

// 0x00610eb0 -- native Lua callback entry.
int CallTwoObjectsNumberBooleanProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const first = arguments.Object(0);
    void* const second = arguments.Object(1);
    const float value = arguments.Number(2);
    const unsigned flag = arguments.Boolean(3);
    reinterpret_cast<void (*)(void*, void*, float, unsigned)>(function)(
        first, second, value, flag);
    return 0;
}

// 0x00610a40 -- native Lua callback entry.
int CallThreeObjectsNumberProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const first = arguments.Object(0);
    void* const second = arguments.Object(1);
    void* const third = arguments.Object(2);
    const float value = arguments.Number(3);
    reinterpret_cast<void (*)(void*, void*, void*, float)>(function)(
        first, second, third, value);
    return 0;
}

// 0x00610900 -- native Lua callback entry.
int CallSimulationObjectIntegerProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const simable = arguments.SimulationObject(0);
    const int value = arguments.Integer(1);
    reinterpret_cast<void (*)(void*, int)>(function)(simable, value);
    return 0;
}

// 0x006102d0 -- native Lua callback entry.
int CallSimulationObjectProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const simable = arguments.SimulationObject(0);
    reinterpret_cast<void (*)(void*)>(function)(simable);
    return 0;
}

// 0x00610570 -- native Lua callback entry.
int CallSimulationObjectNumberProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    void* const simable = arguments.SimulationObject(0);
    const float value = arguments.Number(1);
    reinterpret_cast<void (*)(void*, float)>(function)(simable, value);
    return 0;
}

}  // namespace nfs::lua::bindings

NFS_BIND_CODE(0x0061b410, nfs::lua::bindings::CallObjectTwoTextsIntegerTwoTextsProcedure);
NFS_DIAGNOSTIC_CODE(0x0061b410, nfs::lua::bindings::CallObjectTwoTextsIntegerTwoTextsProcedure);
NFS_BIND_CODE(0x0061b6d0, nfs::lua::bindings::CallObjectTextTwoBooleansProcedure);
NFS_DIAGNOSTIC_CODE(0x0061b6d0, nfs::lua::bindings::CallObjectTextTwoBooleansProcedure);
NFS_BIND_CODE(0x00610720, nfs::lua::bindings::CallObjectSimulationObjectIntegerProcedure);
NFS_DIAGNOSTIC_CODE(0x00610720, nfs::lua::bindings::CallObjectSimulationObjectIntegerProcedure);
NFS_BIND_CODE(0x006109a0, nfs::lua::bindings::CallObjectTwoNumbersProcedure);
NFS_DIAGNOSTIC_CODE(0x006109a0, nfs::lua::bindings::CallObjectTwoNumbersProcedure);
NFS_BIND_CODE(0x0061b620, nfs::lua::bindings::CallObjectTextProcedure);
NFS_DIAGNOSTIC_CODE(0x0061b620, nfs::lua::bindings::CallObjectTextProcedure);
NFS_BIND_CODE(0x0060cfd0, nfs::lua::bindings::CallObjectProcedure);
NFS_DIAGNOSTIC_CODE(0x0060cfd0, nfs::lua::bindings::CallObjectProcedure);
NFS_BIND_CODE(0x00610620, nfs::lua::bindings::CallIntegerObjectProcedure);
NFS_DIAGNOSTIC_CODE(0x00610620, nfs::lua::bindings::CallIntegerObjectProcedure);
NFS_BIND_CODE(0x006107f0, nfs::lua::bindings::CallTwoObjectsSimulationObjectNumberProcedure);
NFS_DIAGNOSTIC_CODE(0x006107f0, nfs::lua::bindings::CallTwoObjectsSimulationObjectNumberProcedure);
NFS_BIND_CODE(0x00610eb0, nfs::lua::bindings::CallTwoObjectsNumberBooleanProcedure);
NFS_DIAGNOSTIC_CODE(0x00610eb0, nfs::lua::bindings::CallTwoObjectsNumberBooleanProcedure);
NFS_BIND_CODE(0x00610a40, nfs::lua::bindings::CallThreeObjectsNumberProcedure);
NFS_DIAGNOSTIC_CODE(0x00610a40, nfs::lua::bindings::CallThreeObjectsNumberProcedure);
NFS_BIND_CODE(0x00610900, nfs::lua::bindings::CallSimulationObjectIntegerProcedure);
NFS_DIAGNOSTIC_CODE(0x00610900, nfs::lua::bindings::CallSimulationObjectIntegerProcedure);
NFS_BIND_CODE(0x006102d0, nfs::lua::bindings::CallSimulationObjectProcedure);
NFS_DIAGNOSTIC_CODE(0x006102d0, nfs::lua::bindings::CallSimulationObjectProcedure);
NFS_BIND_CODE(0x00610570, nfs::lua::bindings::CallSimulationObjectNumberProcedure);
NFS_DIAGNOSTIC_CODE(0x00610570, nfs::lua::bindings::CallSimulationObjectNumberProcedure);
