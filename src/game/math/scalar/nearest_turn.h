#pragma once
#include "core/original.h"
namespace nfs::math {
// 46B980: select the closest of angle and its two neighbouring degree turns.
float NFS_STDCALL NearestTurn(float reference, float angle);
}
