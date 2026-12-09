#include "core/hook.h"
#include "core/original.h"
#include "game/world/vehicles/carrenderinfo.h"
#include "game/world/original_data/objects.h"

// The small bodies of the car as the world draws it: CarRenderInfo and what
// stands next to it.
//
// Seventeen, out of msvc/. Ten belong to CarRenderInfo -- delta time, radius,
// collider, the lights and the broken lights, the ride info and the attribute
// block at 0x17ac -- and the rest are the debug vehicle selection, the
// parameter accessors and the render connection. EA compiled all seventeen in
// zWorld.obj, and the class names say the same thing the object file does.
//
// CarRenderInfo is the body the routing verdict gets most wrong: thirty of its
// bodies sit in zWorld.obj and `make route` gives it msvc at 0.37.

namespace nfs::world {
namespace {

// Field access off an object base, by offset. The offsets are read from the
// disassembler; nothing here knows the layout of the objects themselves.
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x00737540
void NFS_THISCALL CarRenderInfo_SetDeltaTime(void* self, unsigned value) { At<unsigned>(self, 0x17a4) = value; }
// 0x00737550
float NFS_THISCALL CarRenderInfo_GetDeltaTime(void* self) { return At<float>(self, 0x17a4); }
// 0x00737560
void NFS_THISCALL CarRenderInfo_SetRadius(void* self, unsigned value) { auto* const car_render_info = static_cast<::nfs::world::CarRenderInfo*>(self); car_render_info->field_17a8 = value; }
// 0x00737570
void NFS_THISCALL CarRenderInfo_SetCollider(void* self, unsigned value) { At<unsigned>(self, 0x44) = value; }
// 0x007375B0
void NFS_THISCALL CarRenderInfo_SetFlashing(void* self, unsigned char value) { auto* const car_render_info = static_cast<::nfs::world::CarRenderInfo*>(self); car_render_info->field_17c0 = value; }
// 0x00737630
void NFS_THISCALL CarRenderInfo_SetFEHeight(void* self, unsigned value) { auto* const car_render_info = static_cast<::nfs::world::CarRenderInfo*>(self); car_render_info->field_1174 = value; }
// 0x00737640
unsigned NFS_THISCALL CarRenderInfo_GetRideInfo(void* self) { return At<unsigned>(self, 0x84); }
// 0x00737670
void* NFS_THISCALL CarRenderInfo_GetAttributes(void* self) { return static_cast<unsigned char*>(self) + 0x17ac; }
// 0x00737680
void NFS_THISCALL CarRenderInfo_SetBrokenLights(void* self, unsigned value) { auto* const car_render_info = static_cast<::nfs::world::CarRenderInfo*>(self); car_render_info->field_1624 = value; }
// 0x00737690
void NFS_THISCALL CarRenderInfo_SetLights(void* self, unsigned value) { auto* const car_render_info = static_cast<::nfs::world::CarRenderInfo*>(self); car_render_info->field_1620 = value; }
// 0x0073D840
void NFS_THISCALL ParameterAccessor_SetUpForNewLayer(void*) {}
// 0x0073D8B0
void NFS_STDCALL ParameterAccessorBlend_CaptureData(unsigned, unsigned) {}
// 0x0073D900
void NFS_STDCALL Discard_73d900(unsigned, unsigned) {}
// 0x00748AA0
unsigned NFS_THISCALL CarLoader_DefragmentPool(void* /*self*/) { return 0; }
// 0x00759000
unsigned DebugVehicleSelection_GetName() { return NFS_AT(rdata_008B50E8); }
// 0x00759010
void NFS_STDCALL DebugVehicleSelection_OnRemovedVehicleCache(unsigned) {}
// 0x007592A0
void NFS_STDCALL VehicleRenderConn_OnEvent(unsigned) {}

}  // namespace nfs::world

NFS_BIND_CODE(0x00737540, nfs::world::CarRenderInfo_SetDeltaTime);
NFS_DIAGNOSTIC_CODE(0x00737540, nfs::world::CarRenderInfo_SetDeltaTime);
NFS_BIND_CODE(0x00737550, nfs::world::CarRenderInfo_GetDeltaTime);
NFS_DIAGNOSTIC_CODE(0x00737550, nfs::world::CarRenderInfo_GetDeltaTime);
NFS_BIND_CODE(0x00737560, nfs::world::CarRenderInfo_SetRadius);
NFS_DIAGNOSTIC_CODE(0x00737560, nfs::world::CarRenderInfo_SetRadius);
NFS_BIND_CODE(0x00737570, nfs::world::CarRenderInfo_SetCollider);
NFS_DIAGNOSTIC_CODE(0x00737570, nfs::world::CarRenderInfo_SetCollider);
NFS_BIND_CODE(0x007375b0, nfs::world::CarRenderInfo_SetFlashing);
NFS_DIAGNOSTIC_CODE(0x007375b0, nfs::world::CarRenderInfo_SetFlashing);
NFS_BIND_CODE(0x00737630, nfs::world::CarRenderInfo_SetFEHeight);
NFS_DIAGNOSTIC_CODE(0x00737630, nfs::world::CarRenderInfo_SetFEHeight);
NFS_BIND_CODE(0x00737640, nfs::world::CarRenderInfo_GetRideInfo);
NFS_DIAGNOSTIC_CODE(0x00737640, nfs::world::CarRenderInfo_GetRideInfo);
NFS_BIND_CODE(0x00737670, nfs::world::CarRenderInfo_GetAttributes);
NFS_DIAGNOSTIC_CODE(0x00737670, nfs::world::CarRenderInfo_GetAttributes);
NFS_BIND_CODE(0x00737680, nfs::world::CarRenderInfo_SetBrokenLights);
NFS_DIAGNOSTIC_CODE(0x00737680, nfs::world::CarRenderInfo_SetBrokenLights);
NFS_BIND_CODE(0x00737690, nfs::world::CarRenderInfo_SetLights);
NFS_DIAGNOSTIC_CODE(0x00737690, nfs::world::CarRenderInfo_SetLights);
NFS_BIND_CODE(0x0073d840, nfs::world::ParameterAccessor_SetUpForNewLayer);
NFS_DIAGNOSTIC_CODE(0x0073d840, nfs::world::ParameterAccessor_SetUpForNewLayer);
NFS_BIND_CODE(0x0073d8b0, nfs::world::ParameterAccessorBlend_CaptureData);
NFS_DIAGNOSTIC_CODE(0x0073d8b0, nfs::world::ParameterAccessorBlend_CaptureData);
NFS_BIND_CODE(0x0073d900, nfs::world::Discard_73d900);
NFS_DIAGNOSTIC_CODE(0x0073d900, nfs::world::Discard_73d900);
NFS_BIND_CODE(0x00748aa0, nfs::world::CarLoader_DefragmentPool);
NFS_DIAGNOSTIC_CODE(0x00748aa0, nfs::world::CarLoader_DefragmentPool);
NFS_BIND_CODE(0x00759000, nfs::world::DebugVehicleSelection_GetName);
NFS_DIAGNOSTIC_CODE(0x00759000, nfs::world::DebugVehicleSelection_GetName);
NFS_BIND_CODE(0x00759010, nfs::world::DebugVehicleSelection_OnRemovedVehicleCache);
NFS_DIAGNOSTIC_CODE(0x00759010, nfs::world::DebugVehicleSelection_OnRemovedVehicleCache);
NFS_BIND_CODE(0x007592a0, nfs::world::VehicleRenderConn_OnEvent);
NFS_DIAGNOSTIC_CODE(0x007592a0, nfs::world::VehicleRenderConn_OnEvent);
