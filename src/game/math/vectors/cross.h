#pragma once

namespace nfs::math {

// 0x005C6420: three cdecl pointers, bare RET; EAX returns result.
// EDX is untouched. Peak four x87 temporaries, all inputs precede outputs.
float* CrossIntoLast(const float* left, const float* right, float* result);
using CrossIntoLastFn = decltype(CrossIntoLast);

}  // namespace nfs::math
