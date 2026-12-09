#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// FindNodeByKey, zMisc.obj.

namespace nfs::init {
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

// 0x00659060. The first node of the ring whose head stands at 0x009259A8 that
// holds the key at +0x0C, walking on by +0x04. The ring is closed on
// 0x009259A4.
void* FindNodeByKey_659060(unsigned key) {
    void* const sentinel = reinterpret_cast<void*>(NFS_AT(bss_009259A4));
    void* node = NFS_OBJ(bss_009259A4, .field_04);
    while (node != sentinel) {
        if (At<unsigned>(node, 0xc) == key) {
            return node;
        }
        node = At<void*>(node, 0x4);
    }
    return nullptr;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00659060, nfs::init::FindNodeByKey_659060);
NFS_DIAGNOSTIC_CODE(0x00659060, nfs::init::FindNodeByKey_659060);
