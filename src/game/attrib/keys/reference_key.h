#pragma once

#include "core/original.h"

namespace nfs::attrib {

enum class ReferenceKey {
    Vehicle,
    Chopper,
    Damage,
    Tires,
    Chassis,
    Brakes,
    Engine,
    Transmission,
    Induction,
    Nitrous,
    RigidBody,
};

template <ReferenceKey Key>
unsigned NFS_STDCALL RefKey(void* owner, int index);

}  // namespace nfs::attrib
