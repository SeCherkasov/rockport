// Zero-filled .data: lua.
//
// The original's zero-filled tail of .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.obss$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/lua/original_data/objects.h"

#include "game/lua/runtime/lua_runtime_publication.h"
#include "game/lua/bindings/registry_lifecycle.h"

namespace nfs::lua {

NFS_COPY_BSS(0x0091E0C8)
constinit LuaRuntimePublication NFS_COPY_NAME(luaRuntimePublication) = {};
NFS_COPY_ALIAS(bss_0091E0C8, luaRuntimePublication, 0x00);

NFS_COPY_BSS(0x0091E0D0)
constinit SubscriptionRegistry* volatile NFS_COPY_NAME(subscriptionRegistryPublication) = nullptr;
NFS_COPY_ALIAS(bss_0091E0D0, subscriptionRegistryPublication, 0);

NFS_COPY_BSS(0x0091E0D8)
constinit BindingRegistry* volatile NFS_COPY_NAME(bindingRegistryPublication) = nullptr;
NFS_COPY_ALIAS(bss_0091E0D8, bindingRegistryPublication, 0);

}  // namespace nfs::lua

namespace nfs::copy {

NFS_COPY_BSS(0x0091E0BC)
Bss_0091E0BC NFS_COPY_NAME(bss_0091E0BC) = {};

NFS_COPY_BSS(0x0091E0D4)
NfsPtr NFS_COPY_NAME(bss_0091E0D4) = {};

NFS_COPY_BSS(0x0091E140)
Bss_0091E140 NFS_COPY_NAME(bss_0091E140) = {};

}  // namespace nfs::copy
