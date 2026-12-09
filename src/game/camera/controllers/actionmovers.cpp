#include "game/camera/actions/cd_action_debug_watch_car.h"
#include "game/camera/actions/cd_action_drive.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/camera/legacy/cdactionice.h"
#include "game/camera/legacy/cdactionshowcase.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "game/camera/original_data/objects.h"

// The camera director's actions and their movers: fourteen bodies that the
// shape batches had swept into msvc/.
//
// Nothing about their shape says camera -- a field getter is a field getter --
// so they were grouped with the other nine hundred by form, and the address
// was the only honest name they had. Two independent witnesses now say
// otherwise, and they agree: the class name each one carries (CDActionShowcase,
// CDActionIce, CDActionDrive, CDActionDebugWatchCar, CubicCameraMover,
// CameraMover) and the translation unit EA compiled them in, which is
// zCamera.obj for all fourteen. The addresses themselves prove nothing -- the
// band 0x00466000..0x0046A000 next door holds memory and noise -- but the
// class and the object file were established separately and meet here.
//
// What they are: each action of the director owns a mover, and asks for it
// through a getter off its own base -- 0x20 for Showcase, 0x28 for Drive and
// DebugWatchCar, 0x2c4 for Ice. Reset and SetSpecial are empty in the retail
// build: the original does nothing but return, and the operand of its ret is
// all that is left of the signature. CubicCameraMover keeps its anchor at
// 0x80 and its look-back flag at 0xa1, and its wall clearance is a constant
// in .rdata rather than a field -- 0x008945e8, the same cell half a dozen
// other bodies read.

namespace nfs::camera {
namespace {

// Field access off an object base, by offset. The offsets are read from the
// disassembler; nothing here knows the layout of the objects themselves.
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// The movers each action hands out.
// 0x004739E0
unsigned NFS_THISCALL CDActionShowcase_GetMover(void* self) { return reinterpret_cast<unsigned>(static_cast<CDActionShowcase*>(self)->GetMover()); }
// 0x00473EF0
unsigned NFS_THISCALL CDActionIce_GetMover(void* self) { return reinterpret_cast<unsigned>(static_cast<CDActionIce*>(self)->GetMover()); }
// 0x004811F0
unsigned NFS_THISCALL CDActionDrive_GetMover(void* self) { return static_cast<CDActionDrive*>(self)->GetMover(); }
// 0x00481B90
unsigned NFS_THISCALL CDActionDebugWatchCar_GetMover(void* self) { return reinterpret_cast<unsigned>(static_cast<CDActionDebugWatchCar*>(self)->GetMover()); }

// The cubic mover's own two fields.
// 0x004741E0
unsigned NFS_THISCALL CubicCameraMover_GetAnchor(void* self) { return At<unsigned>(self, 0x80); }
// 0x004741A0
void NFS_THISCALL CubicCameraMover_SetLookBack(void* self, unsigned char value) { auto* const mover = static_cast<CubicCameraMover*>(self); mover->field_a1 = value; }

// The wall clearance is a constant, not a field.
// 0x0046AF90
float CubicCameraMover_MinDistToWall() { return *reinterpret_cast<float*>(NFS_AT(rdata_008945E6, __builtin_offsetof(::nfs::copy::Rdata_008945E6, field_02))); }

// Empty in the retail build. The ret operand is the whole signature.
// 0x0046A820
void NFS_THISCALL CDActionShowcase_Reset(void*) {}
// 0x0046AA40
void NFS_THISCALL CDActionIce_Reset(void*) {}
// 0x0046AA90
void NFS_THISCALL CDActionDebugWatchCar_Reset(void* self) { static_cast<CDActionDebugWatchCar*>(self)->Reset(); }
// 0x004687E0
void NFS_STDCALL CameraMover_Update(unsigned) {}
// 0x004739F0
void NFS_STDCALL CDActionShowcase_SetSpecial(unsigned) {}
// 0x00473F00
void NFS_STDCALL CDActionIce_SetSpecial(unsigned) {}
// 0x00481BA0
void NFS_STDCALL CDActionDebugWatchCar_SetSpecial(unsigned) {}

}  // namespace nfs::camera

NFS_BIND_CODE(0x004687e0, nfs::camera::CameraMover_Update);
NFS_DIAGNOSTIC_CODE(0x004687e0, nfs::camera::CameraMover_Update);
NFS_BIND_CODE(0x0046a820, nfs::camera::CDActionShowcase_Reset);
NFS_DIAGNOSTIC_CODE(0x0046a820, nfs::camera::CDActionShowcase_Reset);
NFS_BIND_CODE(0x0046aa40, nfs::camera::CDActionIce_Reset);
NFS_DIAGNOSTIC_CODE(0x0046aa40, nfs::camera::CDActionIce_Reset);
NFS_BIND_CODE(0x0046aa90, nfs::camera::CDActionDebugWatchCar_Reset);
NFS_DIAGNOSTIC_CODE(0x0046aa90, nfs::camera::CDActionDebugWatchCar_Reset);
NFS_BIND_CODE(0x0046af90, nfs::camera::CubicCameraMover_MinDistToWall);
NFS_DIAGNOSTIC_CODE(0x0046af90, nfs::camera::CubicCameraMover_MinDistToWall);
NFS_BIND_CODE(0x004739e0, nfs::camera::CDActionShowcase_GetMover);
NFS_DIAGNOSTIC_CODE(0x004739e0, nfs::camera::CDActionShowcase_GetMover);
NFS_BIND_CODE(0x004739f0, nfs::camera::CDActionShowcase_SetSpecial);
NFS_DIAGNOSTIC_CODE(0x004739f0, nfs::camera::CDActionShowcase_SetSpecial);
NFS_BIND_CODE(0x004741a0, nfs::camera::CubicCameraMover_SetLookBack);
NFS_DIAGNOSTIC_CODE(0x004741a0, nfs::camera::CubicCameraMover_SetLookBack);
NFS_BIND_CODE(0x004741e0, nfs::camera::CubicCameraMover_GetAnchor);
NFS_DIAGNOSTIC_CODE(0x004741e0, nfs::camera::CubicCameraMover_GetAnchor);
NFS_BIND_CODE(0x00473ef0, nfs::camera::CDActionIce_GetMover);
NFS_DIAGNOSTIC_CODE(0x00473ef0, nfs::camera::CDActionIce_GetMover);
NFS_BIND_CODE(0x00473f00, nfs::camera::CDActionIce_SetSpecial);
NFS_DIAGNOSTIC_CODE(0x00473f00, nfs::camera::CDActionIce_SetSpecial);
NFS_BIND_CODE(0x004811f0, nfs::camera::CDActionDrive_GetMover);
NFS_DIAGNOSTIC_CODE(0x004811f0, nfs::camera::CDActionDrive_GetMover);
NFS_BIND_CODE(0x00481b90, nfs::camera::CDActionDebugWatchCar_GetMover);
NFS_DIAGNOSTIC_CODE(0x00481b90, nfs::camera::CDActionDebugWatchCar_GetMover);
NFS_BIND_CODE(0x00481ba0, nfs::camera::CDActionDebugWatchCar_SetSpecial);
NFS_DIAGNOSTIC_CODE(0x00481ba0, nfs::camera::CDActionDebugWatchCar_SetSpecial);
