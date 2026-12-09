#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56f120(void* self, unsigned char index);
}  // namespace nfs::frontend



// IsCareerFlagged, EA library unit 02.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A3AA0, 65 bytes. Answers whether the career record of the car with
// this handle has its byte +4 set: the player car database sits at +0x414
// of the object at +0x10 of 0x0091CF90, the car record (0x0056ECC0) is
// used unchecked and its byte +0x11 picks the career record (0x0056F120).
// stdcall, ret 0x4.
using CarRecord7a3aa0Fn = void* NFS_THISCALL(void* self, unsigned handle);
using CareerRecord7a3aa0Fn = void* NFS_THISCALL(void* self,
                                                unsigned char index);

bool NFS_THISCALL IsCareerFlagged_7a3aa0(void* /*self*/, unsigned handle) {
    void* const database = static_cast<unsigned char*>(
                               At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10)) +
                           0x414;
    void* const car = CodeAt<CarRecord7a3aa0Fn>(0x0056ecc0u)(database, handle);
    void* const career = ::nfs::Named<CareerRecord7a3aa0Fn>(&::nfs::frontend::RecordAt_56f120)(
        database, At<unsigned char>(car, 0x11));
    if (career == nullptr) {
        return false;
    }
    return At<unsigned char>(career, 0x4) != 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a3aa0, nfs::frontend::IsCareerFlagged_7a3aa0);
NFS_DIAGNOSTIC_CODE(0x007a3aa0, nfs::frontend::IsCareerFlagged_7a3aa0);
