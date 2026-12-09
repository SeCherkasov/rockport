#pragma once
#include "game/math/calculation.h"
#include "core/original.h"

namespace nfs::init {
// 0x00628E00 returns the product before a binary32 publication.
math::Calculation NFS_STDCALL Scale_628e00(float value);
}
