#pragma once

#include <cstddef>

namespace nfs::camera {

struct CameraAI_Director;
struct CameraDirectorAction;

using DirectorActionFactory = CameraDirectorAction*(CameraAI_Director*);

struct __attribute__((may_alias)) DirectorActionRegistration {
    volatile unsigned key;
    DirectorActionFactory* create;
    DirectorActionRegistration* volatile next;
};
static_assert(sizeof(DirectorActionRegistration) == 12);
static_assert(offsetof(DirectorActionRegistration, key) == 0);
static_assert(offsetof(DirectorActionRegistration, create) == 4);
static_assert(offsetof(DirectorActionRegistration, next) == 8);

}  // namespace nfs::camera
