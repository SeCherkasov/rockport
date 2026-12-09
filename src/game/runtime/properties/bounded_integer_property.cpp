#include "game/runtime/properties/bounded_integer_property.h"
#include "core/hook.h"

namespace nfs::runtime {

#define INTEGER_PROPERTY(Address, Offset, Minimum, Maximum) \
template<> int NFS_THISCALL \
BoundedIntegerProperty::StoreNative<0x##Address>(void* storage, int value) { \
    return Store(storage, value, {Offset, Minimum, Maximum}); \
}

INTEGER_PROPERTY(004aca60, 0x8, -8192, 8192)
INTEGER_PROPERTY(004acab0, 0x10, 1, 2)
INTEGER_PROPERTY(004acc90, 0x8, -8192, 8192)
INTEGER_PROPERTY(004ace50, 0xc, -16383, 16383)
INTEGER_PROPERTY(004d2d50, 0x44, -16383, 16383)
INTEGER_PROPERTY(004d2db0, 0x4c, -10000, 10000)
INTEGER_PROPERTY(004d2de0, 0x50, -10000, 10000)
INTEGER_PROPERTY(004d2e10, 0x54, -10000, 10000)
INTEGER_PROPERTY(004d3370, 0x18, -16383, 16383)
INTEGER_PROPERTY(004d35f0, 0x14, -16383, 16383)
INTEGER_PROPERTY(004d3940, 0x14, -16383, 16383)
INTEGER_PROPERTY(004d3c90, 0x18, -16383, 16383)
INTEGER_PROPERTY(004d4ed0, 0x8, -8191, 8191)
INTEGER_PROPERTY(004d4f00, 0xc, -12000, 20000)
INTEGER_PROPERTY(004d50e0, 0xc, -16383, 16383)
INTEGER_PROPERTY(004d5430, 0xc, -16383, 16383)
INTEGER_PROPERTY(004d62f0, 0x8, -16384, 16384)
INTEGER_PROPERTY(004d6f40, 0x18, -16384, 16384)
INTEGER_PROPERTY(004d7080, 0x34, -1023, 1023)
INTEGER_PROPERTY(004d70c0, 0x38, -1023, 1023)
INTEGER_PROPERTY(004d7130, 0x40, -1023, 1023)
INTEGER_PROPERTY(004d7170, 0x44, -1023, 1023)
INTEGER_PROPERTY(004d75f0, 0x8, -8192, 8192)
INTEGER_PROPERTY(004d76d0, 0x1c, -100, 100)
INTEGER_PROPERTY(004d7a50, 0x10, -12000, 19000)
INTEGER_PROPERTY(004d7a80, 0x14, -16383, 16383)
INTEGER_PROPERTY(004d7dc0, 0xc, -11999, 16384)
INTEGER_PROPERTY(004d7df0, 0x10, -16383, 16383)
INTEGER_PROPERTY(004d80b0, 0xc, -11999, 16384)
INTEGER_PROPERTY(004d80e0, 0x10, -16383, 16383)

#undef INTEGER_PROPERTY

}  // namespace nfs::runtime

NFS_BIND_CODE(0x004aca60, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004aca60>);
NFS_DIAGNOSTIC_CODE(0x004aca60, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004aca60>);
NFS_BIND_CODE(0x004acab0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004acab0>);
NFS_DIAGNOSTIC_CODE(0x004acab0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004acab0>);
NFS_BIND_CODE(0x004acc90, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004acc90>);
NFS_DIAGNOSTIC_CODE(0x004acc90, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004acc90>);
NFS_BIND_CODE(0x004ace50, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004ace50>);
NFS_DIAGNOSTIC_CODE(0x004ace50, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004ace50>);
NFS_BIND_CODE(0x004d2d50, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d2d50>);
NFS_DIAGNOSTIC_CODE(0x004d2d50, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d2d50>);
NFS_BIND_CODE(0x004d2db0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d2db0>);
NFS_DIAGNOSTIC_CODE(0x004d2db0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d2db0>);
NFS_BIND_CODE(0x004d2de0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d2de0>);
NFS_DIAGNOSTIC_CODE(0x004d2de0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d2de0>);
NFS_BIND_CODE(0x004d2e10, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d2e10>);
NFS_DIAGNOSTIC_CODE(0x004d2e10, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d2e10>);
NFS_BIND_CODE(0x004d3370, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d3370>);
NFS_DIAGNOSTIC_CODE(0x004d3370, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d3370>);
NFS_BIND_CODE(0x004d35f0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d35f0>);
NFS_DIAGNOSTIC_CODE(0x004d35f0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d35f0>);
NFS_BIND_CODE(0x004d3940, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d3940>);
NFS_DIAGNOSTIC_CODE(0x004d3940, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d3940>);
NFS_BIND_CODE(0x004d3c90, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d3c90>);
NFS_DIAGNOSTIC_CODE(0x004d3c90, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d3c90>);
NFS_BIND_CODE(0x004d4ed0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d4ed0>);
NFS_DIAGNOSTIC_CODE(0x004d4ed0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d4ed0>);
NFS_BIND_CODE(0x004d4f00, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d4f00>);
NFS_DIAGNOSTIC_CODE(0x004d4f00, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d4f00>);
NFS_BIND_CODE(0x004d50e0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d50e0>);
NFS_DIAGNOSTIC_CODE(0x004d50e0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d50e0>);
NFS_BIND_CODE(0x004d5430, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d5430>);
NFS_DIAGNOSTIC_CODE(0x004d5430, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d5430>);
NFS_BIND_CODE(0x004d62f0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d62f0>);
NFS_DIAGNOSTIC_CODE(0x004d62f0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d62f0>);
NFS_BIND_CODE(0x004d6f40, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d6f40>);
NFS_DIAGNOSTIC_CODE(0x004d6f40, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d6f40>);
NFS_BIND_CODE(0x004d7080, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7080>);
NFS_DIAGNOSTIC_CODE(0x004d7080, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7080>);
NFS_BIND_CODE(0x004d70c0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d70c0>);
NFS_DIAGNOSTIC_CODE(0x004d70c0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d70c0>);
NFS_BIND_CODE(0x004d7130, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7130>);
NFS_DIAGNOSTIC_CODE(0x004d7130, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7130>);
NFS_BIND_CODE(0x004d7170, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7170>);
NFS_DIAGNOSTIC_CODE(0x004d7170, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7170>);
NFS_BIND_CODE(0x004d75f0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d75f0>);
NFS_DIAGNOSTIC_CODE(0x004d75f0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d75f0>);
NFS_BIND_CODE(0x004d76d0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d76d0>);
NFS_DIAGNOSTIC_CODE(0x004d76d0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d76d0>);
NFS_BIND_CODE(0x004d7a50, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7a50>);
NFS_DIAGNOSTIC_CODE(0x004d7a50, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7a50>);
NFS_BIND_CODE(0x004d7a80, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7a80>);
NFS_DIAGNOSTIC_CODE(0x004d7a80, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7a80>);
NFS_BIND_CODE(0x004d7dc0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7dc0>);
NFS_DIAGNOSTIC_CODE(0x004d7dc0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7dc0>);
NFS_BIND_CODE(0x004d7df0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7df0>);
NFS_DIAGNOSTIC_CODE(0x004d7df0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d7df0>);
NFS_BIND_CODE(0x004d80b0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d80b0>);
NFS_DIAGNOSTIC_CODE(0x004d80b0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d80b0>);
NFS_BIND_CODE(0x004d80e0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d80e0>);
NFS_DIAGNOSTIC_CODE(0x004d80e0, nfs::runtime::BoundedIntegerProperty::StoreNative<0x004d80e0>);
