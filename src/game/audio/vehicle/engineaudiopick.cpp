#include "game/audio/vehicle/engine_sound_assignment.h"

#include "core/hook.h"

NFS_BIND_CODE(0x004f9020, nfs::audio::EngineSoundAssignment::Assign);
NFS_DIAGNOSTIC_CODE(0x004f9020, nfs::audio::EngineSoundAssignment::Assign);
