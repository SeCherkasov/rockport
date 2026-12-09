#include "core/hook.h"
#include "core/original.h"

namespace nfs::math { void QuaternionFromEulerAngles(const float*, float*); }
namespace nfs::sweep39 {
// Degree conversion from shared rdata.cpp, address 0x0089551c.
void ReadEulerTripleAsQuaternion_4995d0(const float** cursor, float* result) {
    float angles[3];
    const float* read = *cursor;

    angles[0] = read[0] * 0.017453292f;
    *cursor = read + 1;
    angles[1] = read[1] * 0.017453292f;
    *cursor = read + 2;
    angles[2] = read[2] * 0.017453292f;
    *cursor = read + 3;

    nfs::math::QuaternionFromEulerAngles(angles, result);
}
}
#if defined(__i386__)
NFS_BIND_CODE(0x004995d0, nfs::sweep39::ReadEulerTripleAsQuaternion_4995d0);
NFS_DIAGNOSTIC_CODE(0x004995d0, nfs::sweep39::ReadEulerTripleAsQuaternion_4995d0);

#endif
