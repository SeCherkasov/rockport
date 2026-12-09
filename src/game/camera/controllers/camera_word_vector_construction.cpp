#include "game/camera/controllers/camera_word_vector.h"
#include "game/camera/original_data/interface_tables.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {

static_assert(offsetof(::nfs::copy::Rdata_00895298, field_04) == 4);

CameraWordVector* __attribute__((force_align_arg_pointer, noinline))
CameraWordVector::InitializeDerivedCopy(const CameraWordVector& source,
                                      unsigned derivedTable) {
    InitializeCopy(source);
    table = derivedTable;
    return this;
}

namespace {

// The source pointer is copied from the incoming word before the owner call.
// The base owns copying and cleanup; this operation publishes only its table.
CameraWordVector* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
InitializeDerivedCameraWords(CameraWordVector* vector,
                             const CameraWordVector* source) {
    return vector->InitializeDerivedCopy(*source, ::nfs::camera::interface_tables::kDerivedWordVector.Address());
}

CameraWordVector* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
InitializeDerivedCameraWordsWithAlternateTable(
    CameraWordVector* vector, const CameraWordVector* source) {
    return vector->InitializeDerivedCopy(
        *source, ::nfs::camera::interface_tables::kRegistryWordVector.Address());
}

}  // namespace
}  // namespace nfs::camera

NFS_BIND_CODE(0x00485B80, nfs::camera::InitializeDerivedCameraWords);
NFS_DIAGNOSTIC_CODE(0x00485B80, nfs::camera::InitializeDerivedCameraWords);
NFS_BIND_CODE(0x00486000, nfs::camera::InitializeDerivedCameraWordsWithAlternateTable);
NFS_DIAGNOSTIC_CODE(0x00486000, nfs::camera::InitializeDerivedCameraWordsWithAlternateTable);
