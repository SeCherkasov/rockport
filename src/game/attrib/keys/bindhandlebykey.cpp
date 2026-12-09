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

NFS_BIND_CODE(0x004103a0, nfs::shape15::BindHandleByKey<0xd6d4330bu>);
NFS_DIAGNOSTIC_CODE(0x004103a0, nfs::shape15::BindHandleByKey<0xd6d4330bu>);
NFS_BIND_CODE(0x004ba730, nfs::shape15::BindHandleByKey<0x3473edcdu>);
NFS_DIAGNOSTIC_CODE(0x004ba730, nfs::shape15::BindHandleByKey<0x3473edcdu>);
NFS_BIND_CODE(0x004e4e70, nfs::shape15::BindHandleByKey<0xfbffb107u>);
NFS_DIAGNOSTIC_CODE(0x004e4e70, nfs::shape15::BindHandleByKey<0xfbffb107u>);
NFS_BIND_CODE(0x00580630, nfs::shape15::BindHandleByKey<0x5d417978u>);
NFS_DIAGNOSTIC_CODE(0x00580630, nfs::shape15::BindHandleByKey<0x5d417978u>);
NFS_BIND_CODE(0x0076c4d0, nfs::shape15::BindHandleByKey<0x6d90da55u>);
NFS_DIAGNOSTIC_CODE(0x0076c4d0, nfs::shape15::BindHandleByKey<0x6d90da55u>);

}  // namespace
