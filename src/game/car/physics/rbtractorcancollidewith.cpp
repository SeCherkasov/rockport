#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/car/physics/rbtractor.h"

namespace nfs::sweep01 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

}  // namespace

// 0x0069B3D0, `ret 0x4`: the answer is a byte and only a byte -- the original
// leaves the rest of eax as it found it. Two objects are compared through what
// they hang at +0x1A4 and +0x48; where those agree the answer is no, and where
// they do not it is what the two type bytes at +0x1D say.
bool NFS_THISCALL RBTractor_CanCollideWith(void* self, void* other) {
    auto* const rb_tractor = static_cast<::nfs::car::RBTractor*>(self);
    void* const mine = rb_tractor->field_1a4;
    bool shared = false;
    if (mine != nullptr && rb_tractor->field_1b0 != 0) {
        void* const theirs = (other != nullptr) ? Bytes(other, 0x48) : nullptr;
        if (theirs != nullptr) {
            shared = At<void*>(mine, 4) == At<void*>(theirs, 4);
        }
    }
    if (shared) {
        return false;
    }
    if (rb_tractor->field_170 == 0) {
        return false;
    }
    if ((At<unsigned char>(*rb_tractor->field_78, 0x1d) & 1) == 0) {
        return true;
    }
    if ((At<unsigned char>(*At<void**>(other, 0x78), 0x1d) & 1) == 0) {
        return true;
    }
    return false;
}

}  // namespace nfs::sweep01

NFS_BIND_CODE(0x0069b3d0, nfs::sweep01::RBTractor_CanCollideWith);
NFS_DIAGNOSTIC_CODE(0x0069b3d0, nfs::sweep01::RBTractor_CanCollideWith);
