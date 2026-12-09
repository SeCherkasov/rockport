#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/sim/legacy/sim_model.h"

// TakeSample, zPhysics.obj.

namespace nfs::car {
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

// 0x0066B380. A float and a byte taken off the record, and the word at +0xDC
// handed back to it.
bool NFS_THISCALL TakeSample_66b380(void* self, void* record) {
    auto* const obj = static_cast<::nfs::sim::Sim_Model*>(self);
    obj->field_64 = At<float>(record, 0x8);
    obj->field_68 = At<unsigned char>(record, 0x4);
    At<unsigned>(record, 0xc) = obj->field_dc;
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066b380, nfs::car::TakeSample_66b380);
NFS_DIAGNOSTIC_CODE(0x0066b380, nfs::car::TakeSample_66b380);
