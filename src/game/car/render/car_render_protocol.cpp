#include "game/car/render/car_part_grid.h"
#include "game/car/render/car_render_conn.h"
#include "core/hook.h"
#include <cstdint>

namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
void* eMulVector(void*, const void*, const void*);
}
namespace nfs::car {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using Real = float __attribute__((may_alias));
}

unsigned CarRenderConn::FindPart(int column) {
    if (column < 0) return 0;
    auto* const grid = reinterpret_cast<CarPartGrid*>(renderInfo);
    if (grid == nullptr || column > 76) return 0;
    return FindCarPart(grid, column);
}
unsigned CarRenderConn::HidePart(int column) {
    if (column < 0) return 0;
    auto* const grid = renderInfo;
    return grid == nullptr ? 0 : SetCarPartColumn(reinterpret_cast<CarPartGrid*>(grid), column, 1u);
}
unsigned CarRenderConn::ShowPart(int column) {
    auto* const grid = renderInfo;
    // Retain the accepted empty-grid reply; native leaves EAX unspecified.
    return grid == nullptr ? 0 : SetCarPartColumn(reinterpret_cast<CarPartGrid*>(grid), column, 0u);
}
int CarRenderConn::IsSettled() const {
    return framePending == 0 && lifecycle == 3 ? 1 : 0;
}
int CarRenderConn::IsActive() const { return lifecycle >= 2 ? 1 : 0; }
void CarRenderConn::FinishLoading() {
    if (lifecycle >= 2) {
        lifecycle = 3;
        framePending = 0;
    }
}
void CarRenderConn::BuildRenderMatrix(void* destination) {
    // Native retains the output pointer across both calls, but reloads basis.
    asm volatile("" : "+r"(destination));
    math::CopyMatrix4x4_444fe0(destination, renderBasis);
    const unsigned y = renderOrigin[1];
    const unsigned x = renderOrigin[0];
    const unsigned z = renderOrigin[2];
    const unsigned w = renderOrigin[3];
    alignas(16) unsigned vector[4];
    vector[0] = x; vector[1] = y; vector[2] = z; vector[3] = w;
    alignas(16) float offset[4];
    math::eMulVector(offset, renderBasis, vector);
    auto* const matrix = reinterpret_cast<volatile Real*>(destination);
    matrix[12] = static_cast<long double>(matrix[12]) - offset[0];
    matrix[13] = static_cast<long double>(matrix[13]) - offset[1];
    matrix[14] = static_cast<long double>(matrix[14]) - offset[2];
}
void CarRenderConn::HandleRenderEvent(int mode) {
    if (mode == 0) weatherFlags = weatherFlags | 2u;
    else if (mode == 3) steeringEventBits = 0x3f800000u;
    else if (mode == 4) steeringEventBits = 0xbf800000u;
}

unsigned NFS_THISCALL FindVehicleRenderPart(CarRenderConn* owner, int column) { return owner->FindPart(column); }
unsigned NFS_THISCALL HideVehicleRenderPart(CarRenderConn* owner, int column) { return owner->HidePart(column); }
unsigned NFS_THISCALL ShowVehicleRenderPart(CarRenderConn* owner, int column) { return owner->ShowPart(column); }
int NFS_THISCALL IsVehicleRenderSettled(CarRenderConn* owner) { return owner->IsSettled(); }
int NFS_THISCALL IsVehicleRenderActive(CarRenderConn* owner) { return owner->IsActive(); }
void NFS_THISCALL FinishVehicleRenderLoading(CarRenderConn* owner, unsigned) { owner->FinishLoading(); }
void NFS_THISCALL BuildVehicleRenderMatrix(CarRenderConn* owner, void* matrix) { owner->BuildRenderMatrix(matrix); }
void NFS_THISCALL HandleCarRenderEvent(CarRenderConn* owner, int mode) { owner->HandleRenderEvent(mode); }
} // namespace nfs::car

NFS_BIND_CODE(0x00738940, nfs::car::IsVehicleRenderSettled);
NFS_DIAGNOSTIC_CODE(0x00738940, nfs::car::IsVehicleRenderSettled);

NFS_BIND_CODE(0x00738960, nfs::car::FindVehicleRenderPart);
NFS_DIAGNOSTIC_CODE(0x00738960, nfs::car::FindVehicleRenderPart);

NFS_BIND_CODE(0x00739070, nfs::car::HandleCarRenderEvent);
NFS_DIAGNOSTIC_CODE(0x00739070, nfs::car::HandleCarRenderEvent);

NFS_BIND_CODE(0x00759290, nfs::car::IsVehicleRenderActive);
NFS_DIAGNOSTIC_CODE(0x00759290, nfs::car::IsVehicleRenderActive);

NFS_BIND_CODE(0x007389a0, nfs::car::HideVehicleRenderPart);
NFS_DIAGNOSTIC_CODE(0x007389a0, nfs::car::HideVehicleRenderPart);

NFS_BIND_CODE(0x007389c0, nfs::car::ShowVehicleRenderPart);
NFS_DIAGNOSTIC_CODE(0x007389c0, nfs::car::ShowVehicleRenderPart);

NFS_BIND_CODE(0x007389e0, nfs::car::IsVehicleRenderActive);
NFS_DIAGNOSTIC_CODE(0x007389e0, nfs::car::IsVehicleRenderActive);

NFS_BIND_CODE(0x007389f0, nfs::car::FinishVehicleRenderLoading);
NFS_DIAGNOSTIC_CODE(0x007389f0, nfs::car::FinishVehicleRenderLoading);

NFS_BIND_CODE(0x00738b40, nfs::car::BuildVehicleRenderMatrix);
NFS_DIAGNOSTIC_CODE(0x00738b40, nfs::car::BuildVehicleRenderMatrix);

NFS_BIND_CODE(0x006c8470, nfs::car::IsVehicleRenderActive);
NFS_DIAGNOSTIC_CODE(0x006c8470, nfs::car::IsVehicleRenderActive);
