#pragma once

// A legacy call may need the address of a function-pointer cell. On Windows
// use the MinGW IAT cell itself; on Linux use the cell holding the i386 ABI
// adapter. Callers still supply the function type or exact assembly call.
#define NFS_IMPORT_NATIVE_LABEL(spec) NFS_IMPORT_NATIVE_LABEL_IMPL(spec)
#ifdef NFS_NATIVE_LINUX
#define NFS_IMPORT_NATIVE_LABEL_IMPL(original, linux_cell, windows_cell) linux_cell
#else
#define NFS_IMPORT_NATIVE_LABEL_IMPL(original, linux_cell, windows_cell) windows_cell
#endif

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace nfs::platform::imports {

#define NFS_DECLARE_PLATFORM_IMPORT(name)                                     \
    extern unsigned char cell_##name[]                                        \
        __asm__(NFS_IMPORT_NATIVE_LABEL(NFS_IMPORT_SPEC_##name));
#include "platform/import_slots.inc"
#undef NFS_DECLARE_PLATFORM_IMPORT

}  // namespace nfs::platform::imports

#define NFS_IMPORT_AT(name)                                                   \
    (reinterpret_cast<unsigned>(::nfs::platform::imports::cell_##name))
#define NFS_ASM_IMPORT(name) NFS_IMPORT_NATIVE_LABEL(NFS_IMPORT_SPEC_##name)
#else
// The diff fixture runs against the original image and reads its own IAT.
#define NFS_DECLARE_PLATFORM_IMPORT(name)
#include "platform/import_slots.inc"
#undef NFS_DECLARE_PLATFORM_IMPORT

#define NFS_IMPORT_ORIGINAL_ADDRESS(spec) NFS_IMPORT_ORIGINAL_ADDRESS_IMPL(spec)
#define NFS_IMPORT_ORIGINAL_ADDRESS_IMPL(original, linux_cell, windows_cell) original
#define NFS_IMPORT_ORIGINAL_LABEL(spec) NFS_IMPORT_ORIGINAL_LABEL_IMPL(spec)
#define NFS_IMPORT_ORIGINAL_LABEL_IMPL(original, linux_cell, windows_cell) #original
#define NFS_IMPORT_AT(name)                                                   \
    (static_cast<unsigned>(NFS_IMPORT_ORIGINAL_ADDRESS(NFS_IMPORT_SPEC_##name)))
#define NFS_ASM_IMPORT(name) NFS_IMPORT_ORIGINAL_LABEL(NFS_IMPORT_SPEC_##name)
#endif
