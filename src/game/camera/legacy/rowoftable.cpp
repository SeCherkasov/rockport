#include "core/field.h"
#include "game/anim/resources/scene_resource_state.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0046E940. One row of the table at 0x0090D9E4, whose first word is the row
// count and whose rows are eight bytes each. No table, or an index at or past
// the count, answers nothing. The original also reads the second word of the
// row and drops it into a stack slot it never reads back.
void* RowOfTable(unsigned index) {
    void* const table = ::nfs::anim::SceneChunk37060();
    if (table == nullptr) {
        return nullptr;
    }
    if (index >= At<unsigned>(table, 0x0)) {
        return nullptr;
    }
    return At<void*>(table, 0x4 + index * 0x8u);
}
NFS_BIND_CODE(0x0046e940, nfs::camera::RowOfTable);
NFS_DIAGNOSTIC_CODE(0x0046e940, nfs::camera::RowOfTable);

}  // namespace nfs::camera
