#pragma once
#include "core/original.h"
#include "game/math/calculation.h"
namespace nfs::math {
// The input contains only slope and offset at byte offsets 0 and 4.
Calculation NFS_THISCALL MapLinear_653f20(void* self, float value);
int RoundScaled_654010(float value);
// 0x00401750 / 0x004018D0: raw forward copy, source before destination.
void CopyMatrix4x4(const float* source, float* destination);
// 0x00472340: three scalar Hermite records, spaced 44 bytes apart.
void NFS_THISCALL PrepareThreeStepBlocks(void* self);
}
