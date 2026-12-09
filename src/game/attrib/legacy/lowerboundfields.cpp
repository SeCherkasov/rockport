#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

struct ClassFieldDesc;
ClassFieldDesc* FieldLowerBound(ClassFieldDesc* first, ClassFieldDesc* last,
                                const unsigned* key, void*);

}  // namespace nfs::attrib

namespace nfs::shape19 {

::nfs::attrib::ClassFieldDesc* LowerBoundFields(
    ::nfs::attrib::ClassFieldDesc* first, ::nfs::attrib::ClassFieldDesc* last,
    const unsigned* key) {
    return ::nfs::attrib::FieldLowerBound(first, last, key, nullptr);
}

}  // namespace nfs::shape19

namespace {

NFS_BIND_CODE(0x00456fd0, nfs::shape19::LowerBoundFields);
NFS_DIAGNOSTIC_CODE(0x00456fd0, nfs::shape19::LowerBoundFields);

}  // namespace
