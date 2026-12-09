#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// CdeclFindByField4, zSpeech.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace

// 0x00703780: range find over an array of pointers by field+4, matching a
// null element to a null key too (mirrors std::find_if's "return end").
void** CdeclFindByField4(void** begin, void** end, void* key) {
    for (void** it = begin; it != end; ++it) {
        void* elem = *it;
        if (elem == nullptr) {
            if (key == nullptr) return it;
            continue;
        }
        if (key == nullptr) continue;
        if (At<void*>(elem, 4) == At<void*>(key, 4)) return it;
    }
    return end;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00703780, nfs::sweep03::CdeclFindByField4);
NFS_DIAGNOSTIC_CODE(0x00703780, nfs::sweep03::CdeclFindByField4);
