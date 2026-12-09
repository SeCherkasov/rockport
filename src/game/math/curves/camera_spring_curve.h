#pragma once
#include "core/original.h"
namespace nfs::math {
// The camera records are eleven binary32 words, ending in phase/tag shorts.
void StepCameraSpring(void*);
void StepCameraCurve(void*, float step, float speedLimit, float accelerationLimit);
#if defined(__x86_64__)
void StepSpring(void*);
void NFS_THISCALL StepCurve_46bdc0(void*, float, float, float);
#endif
}
