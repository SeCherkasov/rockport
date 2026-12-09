#include "platform/threads.h"
#include "platform/imports.h"
#include "core/hook.h"
#include "core/original.h"

// Import thunks of ADVAPI32.dll (registry), SHELL32.dll and SHFOLDER.dll:
// six bytes of `jmp DWORD PTR ds:<IAT slot>` each. No code calls the
// thunks; the game reads the registry slots directly from its install
// settings reader (frontend/registrysettings.cpp) and the folder slot from
// its save-folder lookup, which places them here. Each body reads the slot
// at every call and calls through it with the import's documented
// arguments, all stdcall (WINAPI), so the import clears the words exactly
// as it does behind the original jump.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007E88C2, 6 bytes. RegQueryValueExA (slot 0x00890010): key, value
// name, reserved, type out, data out, size in/out. stdcall, six words.
using RegQuery7e88c2Fn = long NFS_STDCALL(void* key, const char* name,
                                          unsigned* reserved,
                                          unsigned* type, void* data,
                                          unsigned* size);

long NFS_STDCALL RegQueryValueExA_7e88c2(void* key, const char* name,
                                         unsigned* reserved, unsigned* type,
                                         void* data, unsigned* size) {
    return ::nfs::platform::QueryRegistryValue(key, name, reserved, type,
                                                  data, size);
}

// 0x007E88C8, 6 bytes. RegSetValueExA (slot 0x0089000C): key, value name,
// reserved, type, data, size. stdcall, six words.
using RegSet7e88c8Fn = long NFS_STDCALL(void* key, const char* name,
                                        unsigned reserved, unsigned type,
                                        const void* data, unsigned size);

long NFS_STDCALL RegSetValueExA_7e88c8(void* key, const char* name,
                                       unsigned reserved, unsigned type,
                                       const void* data, unsigned size) {
    return Global<RegSet7e88c8Fn*>(NFS_IMPORT_AT(RegSetValueExA))(key, name, reserved, type,
                                                data, size);
}

// 0x007E88CE, 6 bytes. RegCloseKey (slot 0x00890008): key. stdcall, one
// word.
using RegClose7e88ceFn = long NFS_STDCALL(void* key);

long NFS_STDCALL RegCloseKey_7e88ce(void* key) {
    return ::nfs::platform::CloseRegistryKey(key);
}

// 0x007E88D4, 6 bytes. RegOpenKeyExA (slot 0x00890004): key, sub-key name,
// options, access mask, key out. stdcall, five words.
using RegOpen7e88d4Fn = long NFS_STDCALL(void* key, const char* sub_key,
                                         unsigned options, unsigned access,
                                         void** out);

long NFS_STDCALL RegOpenKeyExA_7e88d4(void* key, const char* sub_key,
                                      unsigned options, unsigned access,
                                      void** out) {
    return Global<RegOpen7e88d4Fn*>(NFS_IMPORT_AT(RegOpenKeyExA))(key, sub_key, options,
                                                 access, out);
}

// 0x007E88DA, 6 bytes. RegCreateKeyA (slot 0x00890000): key, sub-key name,
// key out. stdcall, three words.
using RegCreate7e88daFn = long NFS_STDCALL(void* key, const char* sub_key,
                                           void** out);

long NFS_STDCALL RegCreateKeyA_7e88da(void* key, const char* sub_key,
                                      void** out) {
    return Global<RegCreate7e88daFn*>(NFS_IMPORT_AT(RegCreateKeyA))(key, sub_key, out);
}

// 0x007E88E0, 6 bytes. SHGetFolderPathA (SHFOLDER.dll, slot 0x008902EC):
// owner window, folder id, token, flags, path out. stdcall, five words.
using GetFolderPath7e88e0Fn = long NFS_STDCALL(void* owner, int folder,
                                               void* token, unsigned flags,
                                               char* path);

long NFS_STDCALL SHGetFolderPathA_7e88e0(void* owner, int folder,
                                         void* token, unsigned flags,
                                         char* path) {
    return Global<GetFolderPath7e88e0Fn*>(NFS_IMPORT_AT(SHGetFolderPathA))(owner, folder, token,
                                                       flags, path);
}

// 0x007E88E6, 6 bytes. ShellExecuteA (SHELL32.dll, slot 0x008902E4):
// owner window, operation, file, parameters, directory, show command;
// answers an instance-typed status. stdcall, six words.
using ShellExecute7e88e6Fn = void* NFS_STDCALL(
    void* owner, const char* operation, const char* file,
    const char* parameters, const char* directory, int show);

void* NFS_STDCALL ShellExecuteA_7e88e6(void* owner, const char* operation,
                                       const char* file,
                                       const char* parameters,
                                       const char* directory, int show) {
    return Global<ShellExecute7e88e6Fn*>(NFS_IMPORT_AT(ShellExecuteA))(
        owner, operation, file, parameters, directory, show);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007e88c2, nfs::frontend::RegQueryValueExA_7e88c2);
NFS_DIAGNOSTIC_CODE(0x007e88c2, nfs::frontend::RegQueryValueExA_7e88c2);
NFS_BIND_CODE(0x007e88c8, nfs::frontend::RegSetValueExA_7e88c8);
NFS_DIAGNOSTIC_CODE(0x007e88c8, nfs::frontend::RegSetValueExA_7e88c8);
NFS_BIND_CODE(0x007e88ce, nfs::frontend::RegCloseKey_7e88ce);
NFS_DIAGNOSTIC_CODE(0x007e88ce, nfs::frontend::RegCloseKey_7e88ce);
NFS_BIND_CODE(0x007e88d4, nfs::frontend::RegOpenKeyExA_7e88d4);
NFS_DIAGNOSTIC_CODE(0x007e88d4, nfs::frontend::RegOpenKeyExA_7e88d4);
NFS_BIND_CODE(0x007e88da, nfs::frontend::RegCreateKeyA_7e88da);
NFS_DIAGNOSTIC_CODE(0x007e88da, nfs::frontend::RegCreateKeyA_7e88da);
NFS_BIND_CODE(0x007e88e0, nfs::frontend::SHGetFolderPathA_7e88e0);
NFS_DIAGNOSTIC_CODE(0x007e88e0, nfs::frontend::SHGetFolderPathA_7e88e0);
NFS_BIND_CODE(0x007e88e6, nfs::frontend::ShellExecuteA_7e88e6);
NFS_DIAGNOSTIC_CODE(0x007e88e6, nfs::frontend::ShellExecuteA_7e88e6);
