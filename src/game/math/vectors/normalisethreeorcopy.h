#pragma once

namespace nfs::math {

// 0x005C67F0: two cdecl pointers, bare RET, no incoming word writes.
// MOV EAX,[ESP+8] precedes both branches; neither changes EAX afterward.
// EAX therefore returns the destination pointer for both normalise and copy.
float* NormaliseThreeOrCopy(const float* source, float* result);
using NormaliseThreeOrCopyFn = decltype(NormaliseThreeOrCopy);

}  // namespace nfs::math
