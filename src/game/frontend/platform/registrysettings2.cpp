#include "core/hook.h"
#include "platform/imports.h"
#include "core/original.h"

// One more registry writer of the settings code. Belongs next to
// frontend/registrysettings.cpp.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// RegSetValueExA, read from its import slot 0x0089000C: stdcall, six
// words, answers the status.
using RegSet6c1be0Fn = long NFS_STDCALL(void* key, const char* name,
                                        unsigned reserved, unsigned type,
                                        const void* data, unsigned size);

// 0x006C1BE0, 30 bytes. Writes the four bytes at `value` under `name` into
// the key held at `*key` as REG_DWORD (type 4, size 4, reserved 0); the
// status stays in eax. Cdecl, three words, `ret`.
long WriteDword_6c1be0(void* const* key, const char* name,
                       const void* value) {
    return Global<RegSet6c1be0Fn*>(NFS_IMPORT_AT(RegSetValueExA))(*key, name, 0u, 4u, value,
                                                4u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006c1be0, nfs::frontend::WriteDword_6c1be0);
NFS_DIAGNOSTIC_CODE(0x006c1be0, nfs::frontend::WriteDword_6c1be0);
