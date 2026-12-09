#include "game/camera/actions/cd_action_ice.h"
#include "game/camera/actions/cd_action_drive.h"
#include "core/field.h"
#include "game/world/collision/world_connection_reference.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/camera/legacy/cdactiondrive.h"
#include "game/camera/legacy/class_00894bac.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep06 {
void NFS_THISCALL CameraAnchor_SetModel(void* self, unsigned key);
}  // namespace nfs::sweep06
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// AquireCar, zCamera.obj.

namespace nfs::camera {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace
// 0x00473FD0. Thiscall, no stack words, `ret`: the showcase-car update of a
// larger class, near kin of AquireCar_473ac0 in band4e6330.cpp. Owner at
// +0x2D8, held car at +0x2E0, reference at +0x2C8, target at +0x2C0. It
// differs in two places. The reference is cleared (0x007869C0 with zero)
// whenever the owner's car is not the held one -- also when nothing is held
// yet -- and only a null car with nothing held skips that. And the found
// car's timing (0x0040E440) goes, narrowed, to the target's +0x74, and its
// second interface (0x0040E4E0, slot +0x08) to the target's flag at +0x7C.
using DriveCarFn = void* NFS_THISCALL(void* self);
using DriveKeyFn = unsigned NFS_THISCALL(void* self);
using DriveHoldFn = void NFS_THISCALL(void* self, void* car);
using DriveSetFn = void NFS_THISCALL(void* self, unsigned key);
using DriveFindFn = void* NFS_THISCALL(void* list, unsigned id);
using DriveFetchFn = unsigned char NFS_THISCALL(void* self, void** out);
using DriveTimeFn = float NFS_THISCALL(void* self);
// 0x004725D0 (CDActionDrive::AquireCar in the reference map). Thiscall, no
// stack words, `ret`. The first half is AquireCar_473ac0's with the owner at
// +0x44, the held car at +0x4C, the reference at +0x34 and the camera anchor
// at +0x30, and one step more: the found car is added as a collision
// listener of the object at +0x20 (0x006FBEA0, name 0x00894C20) before it is
// named to the anchor. Then the car's slot +0x54 is asked for its position
// (slot +0x48, three floats), which goes to the anchor's +0x30..+0x38 -- the
// first word by `mov`, the other two through the coprocessor -- and, when
// the car has a timing (0x0040E440), its slot +0x1C goes, narrowed, to the
// anchor's +0x14 and its slot +0x04 to +0x74 of this object.
using DriveListenFn = void(void* listener, void* object, const char* name);
using DrivePlaceFn = void* NFS_THISCALL(void* self);
using DrivePositionFn = void NFS_THISCALL(void* self, float* position);
using DriveRecordFn = void* NFS_THISCALL(void* self);
using DriveHashFn = unsigned(const char* text);
using DriveWordFn = unsigned NFS_THISCALL(void* self);

void NFS_THISCALL AquireCar_4725d0(void* self) { static_cast<CDActionDrive*>(self)->AcquireCar(); }

}  // namespace nfs::camera

namespace nfs::camera {
using DriveAskFn = int NFS_THISCALL(void* self);

void NFS_THISCALL AquireCar_473fd0(void* self) { static_cast<CDActionIce*>(self)->AcquireCar(); }

}  // namespace nfs::camera

NFS_BIND_CODE(0x004725d0, nfs::camera::AquireCar_4725d0);
NFS_DIAGNOSTIC_CODE(0x004725d0, nfs::camera::AquireCar_4725d0);
NFS_BIND_CODE(0x00473fd0, nfs::camera::AquireCar_473fd0);
NFS_DIAGNOSTIC_CODE(0x00473fd0, nfs::camera::AquireCar_473fd0);
