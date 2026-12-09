#include "game/lua/bindings/native_bindings.h"

#include "game/lua/bindings/binding_arguments.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua::bindings {

// 0x00610280 -- native Lua callback entry.
int CallNumberProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const float value = arguments.Number(0);
    reinterpret_cast<void (*)(float)>(function)(value);
    return 0;
}

// 0x0060a190 -- native Lua callback entry.
int CallProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    reinterpret_cast<void (*)()>(arguments.Function())();
    return 0;
}

// 0x0061b8a0 -- native Lua callback entry.
int CallBooleanTextProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const unsigned flag = arguments.Boolean(0);
    const char* const text = arguments.Text(1);
    reinterpret_cast<void (*)(unsigned, const char*)>(function)(flag, text);
    return 0;
}

// 0x0061b350 -- native Lua callback entry.
int CallTwoTextsProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const char* const first = arguments.Text(0);
    const char* const second = arguments.Text(1);
    reinterpret_cast<void (*)(const char*, const char*)>(function)(first,
                                                                   second);
    return 0;
}

// 0x0060d0a0 -- native Lua callback entry.
int CallBooleanProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const unsigned flag = arguments.Boolean(0);
    reinterpret_cast<void (*)(unsigned)>(function)(flag);
    return 0;
}

// 0x00610370 -- native Lua callback entry.
int CallIntegerProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const int value = arguments.Integer(0);
    reinterpret_cast<void (*)(int)>(function)(value);
    return 0;
}

// 0x006106c0 -- native Lua callback entry.
int CallTwoIntegersProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const int first = arguments.Integer(0);
    const int second = arguments.Integer(1);
    reinterpret_cast<void (*)(int, int)>(function)(first, second);
    return 0;
}

// 0x0061b220 -- native Lua callback entry.
int CallTextProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const char* const text = arguments.Text(0);
    reinterpret_cast<void (*)(const char*)>(function)(text);
    return 0;
}

// 0x0061b5a0 -- native Lua callback entry.
int CallTextNumberProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const char* const text = arguments.Text(0);
    const float value = arguments.Number(1);
    reinterpret_cast<void (*)(const char*, float)>(function)(text, value);
    return 0;
}

// 0x0061b290 -- native Lua callback entry.
int CallTextBooleanProcedure(void* state) {
    ::nfs::lua::BindingArguments arguments(static_cast<::nfs::lua::ValueStack*>(state));
    void* const function = arguments.Function();
    const char* const text = arguments.Text(0);
    const unsigned flag = arguments.Boolean(1);
    reinterpret_cast<void (*)(const char*, unsigned)>(function)(text, flag);
    return 0;
}

}  // namespace nfs::lua::bindings

NFS_BIND_CODE(0x00610280, nfs::lua::bindings::CallNumberProcedure);
NFS_DIAGNOSTIC_CODE(0x00610280, nfs::lua::bindings::CallNumberProcedure);
NFS_BIND_CODE(0x0060a190, nfs::lua::bindings::CallProcedure);
NFS_DIAGNOSTIC_CODE(0x0060a190, nfs::lua::bindings::CallProcedure);
NFS_BIND_CODE(0x0061b8a0, nfs::lua::bindings::CallBooleanTextProcedure);
NFS_DIAGNOSTIC_CODE(0x0061b8a0, nfs::lua::bindings::CallBooleanTextProcedure);
NFS_BIND_CODE(0x0061b350, nfs::lua::bindings::CallTwoTextsProcedure);
NFS_DIAGNOSTIC_CODE(0x0061b350, nfs::lua::bindings::CallTwoTextsProcedure);
NFS_BIND_CODE(0x0060d0a0, nfs::lua::bindings::CallBooleanProcedure);
NFS_DIAGNOSTIC_CODE(0x0060d0a0, nfs::lua::bindings::CallBooleanProcedure);
NFS_BIND_CODE(0x00610370, nfs::lua::bindings::CallIntegerProcedure);
NFS_DIAGNOSTIC_CODE(0x00610370, nfs::lua::bindings::CallIntegerProcedure);
NFS_BIND_CODE(0x006106c0, nfs::lua::bindings::CallTwoIntegersProcedure);
NFS_DIAGNOSTIC_CODE(0x006106c0, nfs::lua::bindings::CallTwoIntegersProcedure);
NFS_BIND_CODE(0x0061b220, nfs::lua::bindings::CallTextProcedure);
NFS_DIAGNOSTIC_CODE(0x0061b220, nfs::lua::bindings::CallTextProcedure);
NFS_BIND_CODE(0x0061b5a0, nfs::lua::bindings::CallTextNumberProcedure);
NFS_DIAGNOSTIC_CODE(0x0061b5a0, nfs::lua::bindings::CallTextNumberProcedure);
NFS_BIND_CODE(0x0061b290, nfs::lua::bindings::CallTextBooleanProcedure);
NFS_DIAGNOSTIC_CODE(0x0061b290, nfs::lua::bindings::CallTextBooleanProcedure);
