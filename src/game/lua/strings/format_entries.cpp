#include "game/lua/strings/string_format.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::lua {
const char* __attribute__((naked, noipa)) PushVFormat_613130(void*, const char*, const unsigned char*) {
    asm volatile("jmp %P0" : : "i"(&StringFormat::FormatV) : "memory");
}
const char* __attribute__((naked, noipa)) PushFormat_6133f0(void*, const char*, ...) {
    asm volatile("jmp %P0" : : "i"(&StringFormat::Format) : "memory");
}
const char* __attribute__((naked, noipa)) PushFormat_6137d0(void*, const char*, ...) {
    asm volatile("jmp %P0" : : "i"(&StringFormat::Format) : "memory");
}
namespace {
void PushTextBody(const char* text, void* state) {
    StringFormat::PushText(text, static_cast<ValueStack*>(state));
}
}
NFS_TAKE_EDX_ESI_CDECL_R(0, void, PushText_6075e0,
    ([[maybe_unused]] const char* text, [[maybe_unused]] void* state), PushTextBody)
}  // namespace nfs::lua

NFS_BIND_CODE(0x00613130, nfs::lua::PushVFormat_613130);
NFS_DIAGNOSTIC_CODE(0x00613130, nfs::lua::PushVFormat_613130);
NFS_BIND_CODE(0x006133f0, nfs::lua::PushFormat_6133f0);
NFS_DIAGNOSTIC_CODE(0x006133f0, nfs::lua::PushFormat_6133f0);
NFS_BIND_CODE(0x006137d0, nfs::lua::PushFormat_6137d0);
NFS_DIAGNOSTIC_CODE(0x006137d0, nfs::lua::PushFormat_6137d0);
NFS_BIND_CODE(0x006075e0, nfs::lua::PushText_6075e0);
NFS_DIAGNOSTIC_CODE(0x006075e0, nfs::lua::PushText_6075e0);
