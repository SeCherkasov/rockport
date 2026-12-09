#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::stl {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x006CEA70. A range of twenty-four-byte records, each one filled with a copy of
// the same record. The original re-reads the source at the head of every turn,
// which is what makes it a fill and not a copy.
void FillRecordRange_6cea70(void* first, const void* last, const void* value) {
    char* target = static_cast<char*>(first);
    if (target == static_cast<const char*>(last)) {
        return;
    }
    do {
        const char* const source = static_cast<const char*>(::nfs::Opaque(value));
        for (unsigned word = 0u; word < 6u; ++word) {
            ::nfs::StoreWord(target, word * 4u, At<unsigned>(source, word * 4u));
        }
        target += 0x18;
    } while (target != static_cast<const char*>(last));
}
NFS_BIND_CODE(0x006cea70, nfs::stl::FillRecordRange_6cea70);
NFS_DIAGNOSTIC_CODE(0x006cea70, nfs::stl::FillRecordRange_6cea70);

}  // namespace nfs::stl
