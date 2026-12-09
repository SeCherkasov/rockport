#include "core/original_data/shared/text_tokens.h"
#include "game/attrib/collections/shared_surface_storage.h"
#include "game/attrib/database/current_database.h"
#include "game/attrib/instances/attrib.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/exit_registry.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::audio {
}  // namespace nfs::audio



// Three bodies that bind a handle to a collection the caller does not name.

namespace nfs::attrib {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x00454640, ours (core/hash.cpp). Cdecl, one stack argument.
using HashFn = unsigned(const char* text);

void ReleaseSharedSurface() {
    CollectionHandle::SharedSurface().Release();
}

int InitializeSharedSurface() {
    CollectionHandle::SharedSurface().InitializeDefaultSurface();
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSharedSurface);
}

}  // namespace

CollectionHandle& CollectionHandle::SharedSurface() {
    return *reinterpret_cast<CollectionHandle*>(::nfs::attrib::SharedSurfaceHandleAddress());
}

// 0x007708B0, thiscall, no stack arguments, bare `ret`.
//
// A constructor: bind the handle at the front of the object to one fixed
// collection -- class 0x6D90DA55, collection 0xEEC2271A, neither of which the
// name table resolves -- and clear the three words behind it. The answer is
// the object itself, which is what MSVC leaves in eax for a constructor.
//
// The two nulls HandleInit is given are pushed before the lookup and survive
// its own cleanup (`add esp,0x8` takes only FindCollection's two words), which
// is why the original looks as though it pushes four arguments and cleans two.
void* NFS_THISCALL WWorld_WWorld(void* self) {
    Collection* const collection = FindCollection(0x6d90da55u, 0xeec2271au);
    HandleInit(static_cast<CollectionHandle*>(self), collection, 0, nullptr);

    unsigned char* const bytes = static_cast<unsigned char*>(self);
    ::nfs::StoreWord(bytes, 0x14, 0u);
    ::nfs::StoreWord(bytes, 0x18, 0u);
    ::nfs::StoreWord(bytes, 0x1c, 0u);
    return self;
}

// 0x006E9790, cdecl, no arguments, bare `ret`.
//
// Three globals filled once: the collection named 0x90A4D09A of class
// 0xFB111FEF, the collection of that same class named "unknown", and the class
// itself. The first is also bound into the handle that lives at 0x00988E80.
//
// The literal "unknown" is hashed at the point of use rather than written as a
// key, because that is what the original does -- 0x008B0478 is the string and
// 0x00454640 the hash it goes through.
void SimSurface_InitSystem() {
    Collection* const first = FindCollection(0xfb111fefu, 0x90a4d09au);
    CollectionHandle::SurfaceFallbackSlot() = first;
    CollectionHandle::SharedSurface().SetCollection(first);

    const unsigned unknown_key =
        ::nfs::Named<HashFn>(&::nfs::HashString)(Text(NFS_AT(unknownLowercaseText)));
    Global<Collection*>(NFS_AT(bss_00988E14)) =
        FindCollection(0xfb111fefu, unknown_key);

    NFS_OBJ(bss_00988E0C, .field_00) =
        DatabaseFindClass(::nfs::attrib::CurrentDatabase(), 0xfb111fefu);
}

// 0x006E9700: bind the parent, or use the current root as a fallback.
CollectionHandle* NFS_THISCALL CollectionHandle::BindParentSurface(
    CollectionHandle* self, CollectionHandle* destination) {
    Collection* const mine = self->collection;
    auto* const rootSlot = reinterpret_cast<Collection* const volatile*>(
        ::nfs::attrib::SharedSurfaceCollectionAddress());
    Collection* const root = *rootSlot;
    if (mine == root) {
        return BindSurfaceCollection(destination, root, 0u, nullptr);
    }

    Collection* const parent = mine != nullptr ? mine->parent : nullptr;
    if (parent != nullptr) {
        return BindSurfaceOrFallback(destination, parent);
    }
    return BindSurfaceCollection(destination, *rootSlot, 0u, nullptr);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x007708b0, nfs::attrib::WWorld_WWorld);
NFS_DIAGNOSTIC_CODE(0x007708b0, nfs::attrib::WWorld_WWorld);
NFS_BIND_CODE(0x006e9790, nfs::attrib::SimSurface_InitSystem);
NFS_DIAGNOSTIC_CODE(0x006e9790, nfs::attrib::SimSurface_InitSystem);
NFS_BIND_CODE(0x006e9700, nfs::attrib::CollectionHandle::BindParentSurface);
NFS_DIAGNOSTIC_CODE(0x006e9700, nfs::attrib::CollectionHandle::BindParentSurface);

NFS_BIND_CODE(0x00888ea0, nfs::attrib::InitializeSharedSurface);
NFS_DIAGNOSTIC_CODE(0x00888ea0, nfs::attrib::InitializeSharedSurface);
