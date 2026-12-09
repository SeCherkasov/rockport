#include "game/frontend/screens/modal_presentation_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape9 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// One less in the counter.
void DecrementModalPackageDepth() {
    --::nfs::frontend::ModalPackageDepthStorage();
}

// One more in the field, and that is also the answer.
template <unsigned Field>
unsigned NFS_THISCALL IncrementField(void* self) {
    return ++At<unsigned>(self, Field);
}

// Whether the count in the field is above zero, which is a signed question.
template <unsigned Field>
unsigned NFS_THISCALL FieldIsPositive(void* self) {
    return At<int>(self, Field) > 0 ? 1u : 0u;
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x00516f00, nfs::shape9::DecrementModalPackageDepth);
NFS_DIAGNOSTIC_CODE(0x00516f00, nfs::shape9::DecrementModalPackageDepth);
NFS_BIND_CODE(0x00517440, nfs::shape9::IncrementField<0x4u>);
NFS_DIAGNOSTIC_CODE(0x00517440, nfs::shape9::IncrementField<0x4u>);
NFS_BIND_CODE(0x005264a0, nfs::shape9::IncrementField<0x4u>);
NFS_DIAGNOSTIC_CODE(0x005264a0, nfs::shape9::IncrementField<0x4u>);
NFS_BIND_CODE(0x005681c0, nfs::shape9::FieldIsPositive<0x14u>);
NFS_DIAGNOSTIC_CODE(0x005681c0, nfs::shape9::FieldIsPositive<0x14u>);

}  // namespace
