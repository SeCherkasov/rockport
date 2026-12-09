#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
void* Attrib_GetCollectionParent(const void* self);;
using Attrib_GetCollectionParentFn = void*(const void* self);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// A front for Attrib::GetCollectionParent (0x00452920,
// attrib/attribgetcollectionparent.cpp) over the collection held at +0x04.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00452920 -- the parent at +0x10 of a collection, 0 for none: cdecl,
// one word, `ret`.
using Parent6e8060Fn = void*(void* collection);

// 0x006E8060, 13 bytes. The parent of the collection at +0x04 of `this`;
// the callee's answer stays in eax. Thiscall, no stack words, `ret`.
void* NFS_THISCALL CollectionParent_6e8060(void* self) {
    return ::nfs::Named<::nfs::attrib::Attrib_GetCollectionParentFn>(&::nfs::attrib::Attrib_GetCollectionParent)(At<void*>(self, 0x4u));
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006e8060, nfs::attrib::CollectionParent_6e8060);
NFS_DIAGNOSTIC_CODE(0x006e8060, nfs::attrib::CollectionParent_6e8060);
