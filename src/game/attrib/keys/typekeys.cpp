#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned NFS_REGPARM3 HashBufferSeeded(unsigned initial, unsigned, const void* data, unsigned length);
}  // namespace nfs



// The static initialisers that hash the three chunk type names read by
// attrib/registry.cpp (kDatabaseTypeKey 0x0090DCE0, kClassTypeKey
// 0x0090DCE4, kCollectionTypeKey 0x0090DCE8).

namespace nfs::attrib {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x004517C0 -- Attrib::hash32: seed in eax, text in ecx, length on the
// stack (caller cleans), answer in eax.
using Hash32884b60Fn = unsigned NFS_REGPARM3(unsigned seed,
                                             unsigned unused_edx,
                                             const void* text,
                                             unsigned length);

}  // namespace

// 0x00884B60, 26 bytes. hash32("Attrib::DatabaseLoadData" at 0x00893CEC,
// 0x18 bytes, seed 0xABCDEF00) into 0x0090DCE0. Cdecl, bare `ret`.
void InitDatabaseKey_884b60() {
    NFS_OBJ(data_0090DCE0) =
        ::nfs::Named<Hash32884b60Fn>(&::nfs::HashBufferSeeded)(
            0xabcdef00u, 0u, reinterpret_cast<const void*>(NFS_AT(rdata_00893CEC)),
            0x18u);
}

// 0x00884B80, 26 bytes. hash32("Attrib::ClassLoadData" at 0x00893D08,
// 0x15 bytes) into 0x0090DCE4. Cdecl, bare `ret`.
void InitClassKey_884b80() {
    NFS_OBJ(data_0090DCE4) =
        ::nfs::Named<Hash32884b60Fn>(&::nfs::HashBufferSeeded)(
            0xabcdef00u, 0u, reinterpret_cast<const void*>(NFS_AT(rdata_00893D08)),
            0x15u);
}

// 0x00884BA0, 26 bytes. hash32("Attrib::CollectionLoadData" at
// 0x00893D20, 0x1A bytes) into 0x0090DCE8. Cdecl, bare `ret`.
void InitCollectionKey_884ba0() {
    NFS_OBJ(data_0090DCE8) =
        ::nfs::Named<Hash32884b60Fn>(&::nfs::HashBufferSeeded)(
            0xabcdef00u, 0u, reinterpret_cast<const void*>(NFS_AT(rdata_00893D20)),
            0x1au);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00884b60, nfs::attrib::InitDatabaseKey_884b60);
NFS_DIAGNOSTIC_CODE(0x00884b60, nfs::attrib::InitDatabaseKey_884b60);
NFS_BIND_CODE(0x00884b80, nfs::attrib::InitClassKey_884b80);
NFS_DIAGNOSTIC_CODE(0x00884b80, nfs::attrib::InitClassKey_884b80);
NFS_BIND_CODE(0x00884ba0, nfs::attrib::InitCollectionKey_884ba0);
NFS_DIAGNOSTIC_CODE(0x00884ba0, nfs::attrib::InitCollectionKey_884ba0);
