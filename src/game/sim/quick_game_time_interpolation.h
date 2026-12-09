#pragma once

namespace nfs::sim {

// Interpolation tail of QuickGame::OnManageTime (0x006F4D10). The caller's
// positive rate is one of the exact binary scales 0.5 and 2.0. Intermediate
// arithmetic on x64 is binary64; moved time rounds to binary32 before the min/max
// call, and current is published as binary32. Native callers require DAZ/FTZ
// clear. The i386 comparison build keeps its original extended arithmetic.
float InterpolateGameTime(const float& step, float& current,
                          float target, double rate);

}  // namespace nfs::sim
