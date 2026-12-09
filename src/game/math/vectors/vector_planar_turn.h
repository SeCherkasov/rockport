#pragma once
#if defined(__i386__)
#define NFS_VECTOR_STDCALL __attribute__((stdcall))
#else
#define NFS_VECTOR_STDCALL
#endif
namespace nfs::math {
// 0x0048E870 and the 0x0049AAB0/0x0049C520 callee-cleanup copies.
void PublishPlanarTurn(const float* from, const float* to, float* result);
void NFS_VECTOR_STDCALL PublishPlanarTurnOwned(const float* from, const float* to, float* result);
} // namespace nfs::math
