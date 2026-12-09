#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::stl {

void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);

}  // namespace nfs::stl

namespace nfs::shape16 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A lookup done once and remembered, but only for one kind of argument: the
// word the argument starts with has to be the one the global names, and nothing
// happens at all otherwise. What is looked up, where it is looked up and where
// the answer is put all differ between the copies.
template <auto Global, unsigned Field, unsigned Key, unsigned Store>
void NFS_THISCALL CacheByKeyIfMatches(void* self, void* other) {
    if (At<void*>(other, 0) != *reinterpret_cast<void**>(Global.Address())) {
        return;
    }
    At<void*>(self, Store) =
        ::nfs::stl::SortedFindValue8(At<void*>(At<void*>(self, Field), 4),
                                     CodeAddress(Key));
}

}  // namespace nfs::shape16

namespace {

NFS_BIND_CODE(0x0069bac0, nfs::shape16::CacheByKeyIfMatches<NFS_COPY_LOCATION(bss_0092C5E0), 0x34u, 0x4039c0u, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x0069bac0, nfs::shape16::CacheByKeyIfMatches<NFS_COPY_LOCATION(bss_0092C5E0), 0x34u, 0x4039c0u, 0x4cu>);
NFS_BIND_CODE(0x0069cd40, nfs::shape16::CacheByKeyIfMatches<NFS_COPY_LOCATION(bss_0092C5F0), 0x34u, 0x403770u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x0069cd40, nfs::shape16::CacheByKeyIfMatches<NFS_COPY_LOCATION(bss_0092C5F0), 0x34u, 0x403770u, 0x80u>);
NFS_BIND_CODE(0x006a3ba0, nfs::shape16::CacheByKeyIfMatches<NFS_COPY_LOCATION(bss_0092C5E0), 0x34u, 0x4039c0u, 0x108u>);
NFS_DIAGNOSTIC_CODE(0x006a3ba0, nfs::shape16::CacheByKeyIfMatches<NFS_COPY_LOCATION(bss_0092C5E0), 0x34u, 0x4039c0u, 0x108u>);

}  // namespace
