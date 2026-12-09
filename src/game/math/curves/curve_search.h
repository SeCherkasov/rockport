#pragma once
#include "game/math/calculation.h"
#if defined(__i386__)
#define NFS_CURVE_THISCALL __attribute__((thiscall))
#else
#define NFS_CURVE_THISCALL
#endif
namespace nfs::math {
Calculation NFS_CURVE_THISCALL Facing_65a3e0(void*, const float*, unsigned);
Calculation NFS_CURVE_THISCALL Project_65a370(void*, const float*, unsigned);
float NFS_CURVE_THISCALL FindParameterForTarget_65a470(void*, const float*, float, float);
float NFS_CURVE_THISCALL FindParameterOfNearestPoint_65a6a0(void*, const float*, float);
void Advance_6519e0(void*, float, float, float);
void NFS_CURVE_THISCALL tCubic3D_Update(void*, float, float, float);
void NFS_CURVE_THISCALL tCubic1D_Update(void*, float, float, float);
void NFS_CURVE_THISCALL tCubic1D_ClampDerivative(void*, float);
}
#undef NFS_CURVE_THISCALL
