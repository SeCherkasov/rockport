#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// CdeclFindGlobalArrayByField10, zWorld.obj.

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

// 0x0073e540: linear scan of a fixed-stride (0x20) global array starting at
// 0x905958 itself (the slot doubles as its own first record), by field+0x10.
void* CdeclFindGlobalArrayByField10(void* key) {
    void* head = *reinterpret_cast<void**>(NFS_AT_INT(data_00905958));
    if (head == nullptr) return nullptr;
    unsigned char* rec = reinterpret_cast<unsigned char*>(NFS_AT_INT(data_00905958));
    for (;;) {
        if (At<void*>(rec, 0x10) == key) {
            return At<void*>(rec, 0);
        }
        void* next = At<void*>(rec, 0x20);
        rec += 0x20;
        if (next == nullptr) return nullptr;
    }
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x0073e540, nfs::sweep03::CdeclFindGlobalArrayByField10);
NFS_DIAGNOSTIC_CODE(0x0073e540, nfs::sweep03::CdeclFindGlobalArrayByField10);
