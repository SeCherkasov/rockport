#pragma once

#include "core/original.h"

namespace nfs::audio {
struct EAXSound;

// The x87 result stays extended until the caller consumes it.
long double NFS_THISCALL PlaybackGain(const EAXSound* sound);
}
