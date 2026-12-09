#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

struct Collection;
struct CollectionHandle;
Collection* FindCollection(unsigned class_key, unsigned collection_key);
CollectionHandle* NFS_THISCALL HandleInit(CollectionHandle* self, Collection* collection, unsigned unknown_0c, void* unknown_00);

}  // namespace nfs::attrib

namespace nfs::shape15 {

// A handle bound to the collection that two keys name: the class is a constant
// of the copy, the collection comes from the caller. MSVC pushed all four words
// once and let the lookup take the first two off, leaving the other two exactly
// where the binding wanted them -- which is why the original pushes four and
// takes only two back. Written out, that is two calls and no cleverness.
template <unsigned Key>
void* NFS_THISCALL BindHandleByKey(void* self, unsigned collection,
                                   unsigned first, void* second) {
    ::nfs::attrib::Collection* const found =
        ::nfs::attrib::FindCollection(Key, collection);
    ::nfs::attrib::HandleInit(
        static_cast<::nfs::attrib::CollectionHandle*>(self), found, first,
        second);
    return self;
}

}  // namespace nfs::shape15

namespace {

NFS_BIND_CODE(0x00580600, nfs::shape15::BindHandleByKey<0x27e73952u>);
NFS_DIAGNOSTIC_CODE(0x00580600, nfs::shape15::BindHandleByKey<0x27e73952u>);

}  // namespace
