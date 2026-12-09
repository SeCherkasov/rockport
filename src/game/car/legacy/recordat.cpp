#include "game/world/original_data/scenery_effect_slots.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

namespace detail {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace detail

// 0x00723C90. Records of six bytes behind the pointer at 0x009A3A64. The
// original folds the stride into two lea's -- index*3, then *2.
void* RecordAt_723c90(unsigned index) {
    char* const base = detail::Global<char*>(NFS_AT_INT(sceneryRecordTable));
    return base + index * 6u;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00723c90, nfs::car::RecordAt_723c90);
NFS_DIAGNOSTIC_CODE(0x00723c90, nfs::car::RecordAt_723c90);
