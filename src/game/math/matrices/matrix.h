#pragma once

#include "core/original.h"
#include "game/math/transforms/transform.h"

namespace nfs::math {

// 0x00445070 / 0x00445090: ECX destination, one source pointer, RET 4.
void* NFS_THISCALL CopyMatrixInto(void* destination, const void* source);

// Existing 0x004700D0 placement: ECX destination, matrix and step words, RET 8.
// Raw publication packets may pass the step bits without a floating load/store.
void NFS_THISCALL PublishFrameDeltas_4700d0(void*, const void*, float);

void BuildLookAtMatrix(void* result, const float* eye,
                       const float* target, const float* up);

// 0x00401670: three cdecl pointers; vector words are snapshotted before stores.
void TransformVector_401670(const void* vector, const void* matrix, void* out);

// 0x006BDB50: cdecl destination plus the whole packed-angle DWORD, bare
// RET, destination pointer in EAX. Only the angle's low half drives sine.
void* eCreateRotationZ(float* result, unsigned angle);
using CreateRotationZFn = decltype(eCreateRotationZ);

// 0x005CAB00: three cdecl pointers, bare ret; sixteen rounded output words.
void MultiplyMatricesBuffered(const void* left, const void* right, void* result);

// 0x004FA510: three cdecl pointers, bare ret; four rounded output words.
void TransformFourVector(const float* vector, const void* matrix, float* result);

}  // namespace nfs::math
