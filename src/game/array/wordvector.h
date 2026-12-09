#pragma once

#include "core/original.h"

namespace nfs::array {
namespace wordvecdetail {
struct WordVec;
}  // namespace wordvecdetail

void NFS_THISCALL WordVecReserve(wordvecdetail::WordVec* self, unsigned wanted);
}  // namespace nfs::array
