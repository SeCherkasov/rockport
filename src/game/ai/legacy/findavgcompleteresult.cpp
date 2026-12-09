#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/ai/legacy/findavgcomplete.h"
#include "game/ai/legacy/class_00891f18.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {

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

// 0x00408FA0. The ratio of the two floats held at +0x00 and +0x04, and zero
// when the divisor is not above zero. The original guards with `test ah,0x41`
// and `jne`, which takes the refusal on "not greater" and on "unordered"
// alike -- the same two the C++ `>` sends there. The quotient stands in st(0)
// at the `ret`, so the answer is wide and the type says so; the other way out
// answers the zero from 0x00890968, which is exact in both widths.
long double NFS_THISCALL FindAvgComplete_Result(const void* self) {
    auto* const findavgcomplete = static_cast<const FindAvgComplete*>(self);
    if (At<float>(self, 0x4) > NFS_OBJ(sharedFloatZero)) {
        return static_cast<long double>(findavgcomplete->field_0) /
               At<float>(self, 0x4);
    }
    return NFS_OBJ(sharedFloatZero);
}

// 0x00432550. Three words laid at +0x14, and the object is not read.
void NFS_THISCALL StoreTripleAt14_432550(void* self, unsigned first,
                                         unsigned second, unsigned third) {
    auto* const obj = static_cast<::nfs::ai::Class_00891F18*>(self);
    obj->field_14 = first;
    obj->field_18 = second;
    obj->field_1c = third;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00408fa0, nfs::ai::FindAvgComplete_Result);
NFS_DIAGNOSTIC_CODE(0x00408fa0, nfs::ai::FindAvgComplete_Result);
NFS_BIND_CODE(0x00432550, nfs::ai::StoreTripleAt14_432550);
NFS_DIAGNOSTIC_CODE(0x00432550, nfs::ai::StoreTripleAt14_432550);
