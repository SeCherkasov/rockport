#pragma once
#include "game/camera/controllers/camera_pose_block.h"
namespace nfs::camera {
// The original mover's numerical response tables at 8ED460 and 8ED5C0.
// Vehicle-specific eye offsets and lens values remain external attributes.
void ScaleNativeDrivingCameraBasis(float speed, float range, float basis[3]);
void SampleNativeDrivingCameraTuning(unsigned mode, float speed, CameraPoseBlock& output);
}
