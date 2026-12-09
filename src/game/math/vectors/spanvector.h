#pragma once
#include "game/math/calculation.h"

#if defined(__i386__)
#include "core/original.h"
#else
#ifndef NFS_THISCALL
#define NFS_THISCALL
#endif
#endif

namespace nfs::math {

// Six exact 37-byte leaves: cdecl pointer, bare RET, wide FSQRT ST0.
Calculation Length3(const float* value);

// Three exact 48-byte leaves: four floats, bare RET, wide FSQRT ST0.
Calculation Length4(const float* value);

// 0x0045F340 returns its direct FSQRT result in wide ST0; 0x005C69A0
// runs the same sequence with the two source pointers reversed.
Calculation Distance3(const float* a, const float* b);
Calculation Distance3Reversed(const float* a, const float* b);

// 0x004021E0 / 0x00469610 return the destination in EAX (cdecl, RET).
float* Subtract3IntoFirst(float* result, const float* left, const float* right);

// Default construction leaves every component untouched, including padding.
void NFS_THISCALL DefaultConstructVector3Element(void* storage);

// Initialize a borrowed three-component vector from its original argument
// transport. The mixed form keeps the first component an opaque DWORD.
float* Initialize3(float* result, float x, float y, float z);
float* Initialize3FirstWord(float* result, unsigned xWord, float y, float z);

}  // namespace nfs::math
