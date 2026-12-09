#pragma once

namespace nfs::render {

void ResetMeshUploadBudget();
bool HasMeshUploadBudget();
void RecordMeshUpload();

}  // namespace nfs::render
