#pragma once

#include "core/original.h"

namespace nfs::camera {

// Camera-space matrix published by the local player's current physics body.
// Every word is initialized even when the player/body is absent.
struct __attribute__((may_alias)) PlayerCameraFrame {
    volatile unsigned words[16];

    void CapturePlayer();
    void InitializeIdentity();
    void CaptureBody(void* body);
    void PublishPosition(const float* position);
};
static_assert(sizeof(PlayerCameraFrame) == 0x40);

// Original47EED0 receives the destination in ESI and has no stack arguments.
void CapturePlayerCameraFrame();
} // namespace nfs::camera
