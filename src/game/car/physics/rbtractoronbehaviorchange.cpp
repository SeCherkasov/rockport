#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/car/physics/rbtractor.h"
#include "core/original_data/shared/objects.h"




namespace nfs::stl {

void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);

}  // namespace nfs::stl

namespace nfs::sweep47 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

// The first word of a message is the id the handlers switch on.
inline unsigned MessageId(const void* message) {
    return *static_cast<const unsigned*>(message);
}

// A message id kept in .data and filled at startup.
inline unsigned Guard(unsigned address) {
    return *reinterpret_cast<const unsigned*>(address);
}

// The lookup every handler performs. The map lives at owner+4 and the key is
// the address of the routine that builds the entry.
inline void* Bind(void* owner, unsigned key) {
    return nfs::stl::SortedFindValue8(At<void*>(owner, 0x4), key);
}

// Others reach the owner through a subobject embedded at +0x48, whose second
// vtable slot answers with it.
using OwnerFn = void* NFS_THISCALL(void* self);
inline void* Owner48(void* self) {
    unsigned char* const sub = static_cast<unsigned char*>(self) + 0x48;
    unsigned char* const vtable = *reinterpret_cast<unsigned char**>(sub);
    return (*reinterpret_cast<OwnerFn**>(vtable + 0x4))(sub);
}

}  // namespace

void NFS_THISCALL RBTractor_OnBehaviorChange(void* self, const void* message) {
    auto* const rb_tractor = static_cast<::nfs::car::RBTractor*>(self);
    if (MessageId(message) == Guard(NFS_AT_INT(bss_009261B8))) {
        rb_tractor->field_1a8 = Bind(Owner48(self), CodeAddress(0x403f90));
    }
    if (MessageId(message) == Guard(NFS_AT_INT(bss_0092C658))) {
        rb_tractor->field_13c = Bind(Owner48(self), CodeAddress(0x404040));
    }
}


}  // namespace nfs::sweep47

NFS_BIND_CODE(0x0069b370, nfs::sweep47::RBTractor_OnBehaviorChange);
NFS_DIAGNOSTIC_CODE(0x0069b370, nfs::sweep47::RBTractor_OnBehaviorChange);
