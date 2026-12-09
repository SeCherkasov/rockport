#include "game/render/geometry/upload_budget.h"
#include "core/hook.h"

namespace nfs::render {
namespace {

constexpr unsigned kMeshUploadsPerFrame = 3;
unsigned meshUploads = 0;

}  // namespace

void ResetMeshUploadBudget() {
    meshUploads = 0;
}

bool HasMeshUploadBudget() {
    return meshUploads < kMeshUploadsPerFrame;
}

void RecordMeshUpload() {
    // Account after uploading: the upload itself can call back into the game.
    ++meshUploads;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c7330, nfs::render::ResetMeshUploadBudget);
NFS_DIAGNOSTIC_CODE(0x006c7330, nfs::render::ResetMeshUploadBudget);
