#pragma once

namespace nfs::math {

// Original cdecl float arguments and binary32-valued ST(0) result on i386;
// ordinary float arguments/result in the native x64 ABI. Equal and unordered
// inputs select the right operand, including the sign of a zero. Native
// callers require DAZ/FTZ clear, as established by game FP initialization.
float Larger(float left, float right);
float Smaller(float left, float right);

// Signalling ordered comparison with an FLD32-equivalent left load.
bool OrderedFloatLess(float left, float right);

}  // namespace nfs::math
