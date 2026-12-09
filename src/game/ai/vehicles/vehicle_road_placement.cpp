#include "game/world/roads/wroadnav.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "core/hook.h"

namespace nfs::ai {
namespace {
struct ResetWindow {
    void* vehicle;
    void* body;
    float* direction;
    const volatile unsigned* mode;
    world::WRoadNav* navigation;
    unsigned heldMode;
};
void InitializeVehicleNavigation(ResetWindow& window) {
    // SETE changes only CL after navigation48. Its high24 remain in the pending
    // flag word, and all three InitAtPoint words precede the position callback.
    asm volatile(
        "movl (%%esi), %%ecx\n\tmovl 4(%%esi), %%ebx\n\tmovl (%%ecx), %%eax\n\t"
        "call *0x48(%%eax)\n\tmovl 12(%%esi), %%edx\n\tmovl (%%edx), %%edx\n\t"
        "movl %%edx, 20(%%esi)\n\ttestl %%edx, %%edx\n\tsete %%cl\n\t"
        "pushl $0x3f800000\n\tmovl 8(%%esi), %%edx\n\tmovl %%eax, %%edi\n\t"
        "movl (%%ebx), %%eax\n\tpushl %%ecx\n\tpushl %%edx\n\tmovl %%ebx, %%ecx\n\t"
        "call *0x20(%%eax)\n\tpushl %%eax\n\tmovl %%edi, %%ecx\n\t"
        "call %c[initialize]\n\tmovl %%edi, 16(%%esi)"
        : "+m"(window)
        : "S"(&window), [initialize] "i"(&world::WRoadNav::InitializeAtPoint)
        : "eax", "ebx", "ecx", "edx", "edi", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
unsigned char PlaceVehicleAtRoadPosition(void* vehicle, const void* point, const void* heading) {
    // Native keeps point/heading in EBX/EDI through both navigation callbacks
    // and state8, then forwards those same pointers to place68.
    unsigned placed;
    asm volatile(
        "pushl $0x3f800000\n\tpushl $0\n\tmovl (%%esi), %%eax\n\t"
        "pushl %%edi\n\tpushl %%ebx\n\tmovl %%esi, %%ecx\n\tcall *0x48(%%eax)\n\t"
        "movl %%eax, %%ecx\n\tcall %c[initialize]\n\t"
        "movl (%%esi), %%edx\n\tmovl %%esi, %%ecx\n\tcall *0x8(%%edx)\n\t"
        "movl (%%eax), %%edx\n\tpushl %%edi\n\tpushl %%ebx\n\tmovl %%eax, %%ecx\n\t"
        "call *0x68(%%edx)"
        : "=a"(placed)
        : "S"(vehicle), "b"(point), "D"(heading), [initialize] "i"(&world::WRoadNav::InitializeAtPoint)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return static_cast<unsigned char>(placed);
}
}
void AIVehicle::ResetDriveToNavigation(unsigned mode) {
    volatile unsigned word = mode;
    ResetDriveToNavigationArgument(word);
}
void AIVehicle::ResetDriveToNavigationArgument(const volatile unsigned& mode) {
    void* const vehicle = driver::VehicleAI(this);
    float direction[3];
    void* const state = driver::TableOf<driver::RouteVehicleTable>(vehicle).state(vehicle);
    driver::TableOf<driver::DriverStateTable>(state).heading(state, direction);
    void* const body = RouteBody();
    ResetWindow window{vehicle, body, direction, &mode, nullptr, 0};
    InitializeVehicleNavigation(window);
    window.navigation->CancelPathFinding();
    if (window.heldMode == 2) window.navigation->SnapToSelectableLane();
    UpdateRoadNavigation();
}
unsigned char AIVehicle::PublishRoadPlacement(void* navigation) {
    auto* const nav = static_cast<world::WRoadNav*>(navigation);
    void* const vehicle = driver::VehicleAI(this);
    void* const state = driver::TableOf<driver::RouteVehicleTable>(vehicle).state(vehicle);
    const unsigned char placed = driver::TableOf<copcar::StateTable>(state).place(
        state, nav->position, &nav->field_bc);
    UpdateRoadNavigation();
    return placed;
}
unsigned char AIVehicle::PlaceFromNavigation(void* other) {
    volatile unsigned word = reinterpret_cast<unsigned>(other);
    return PlaceFromNavigationArgument(word);
}
unsigned char AIVehicle::PlaceFromNavigationArgument(const volatile unsigned& other) {
    void* const vehicle = driver::VehicleAI(this);
    auto* const nav = static_cast<world::WRoadNav*>(
        driver::TableOf<driver::RouteVehicleTable>(vehicle).navigation(vehicle));
    auto* const source = reinterpret_cast<world::WRoadNav*>(other);
    nav->InitializeFromOther(source, 0);
    return PublishRoadPlacement(nav);
}
unsigned char AIVehicle::PlaceOnSegment(unsigned segment, unsigned laneWord, unsigned offsetWord) {
    volatile unsigned words[3] = {segment, laneWord, offsetWord};
    return PlaceOnSegmentArgument(words);
}
unsigned char AIVehicle::PlaceOnSegmentArgument(const volatile unsigned* arguments) {
    void* const vehicle = driver::VehicleAI(this);
    void* const nav = driver::TableOf<driver::RouteVehicleTable>(vehicle).navigation(vehicle);
    const unsigned offset = arguments[2];
    const unsigned lane = arguments[1];
    const unsigned segment = arguments[0];
    // Preserve the original low16/low8/binary32 packet without caller FLD/FSTP.
    world::WRoadNav::InitializeAtSegment(
        static_cast<world::WRoadNav*>(nav), segment, lane, offset);
    return PublishRoadPlacement(nav);
}
unsigned char AIVehicle::PlaceAtRoadPosition(const void* point, const void* heading) {
    void* const vehicle = driver::VehicleAI(this);
    const unsigned char placed = PlaceVehicleAtRoadPosition(vehicle, point, heading);
    UpdateRoadNavigation();
    return placed;
}
struct RoadPlacementEntry {
    __attribute__((noipa)) static void Reset(AIVehicle* vehicle, const volatile unsigned& mode) {
        vehicle->ResetDriveToNavigationArgument(mode);
    }
    __attribute__((noipa)) static unsigned char FromNavigation(AIVehicle* vehicle, const volatile unsigned& other) {
        return vehicle->PlaceFromNavigationArgument(other);
    }
    __attribute__((noipa)) static unsigned char FromSegment(AIVehicle* vehicle, const volatile unsigned* words) {
        return vehicle->PlaceOnSegmentArgument(words);
    }
};
__attribute__((naked)) void NFS_THISCALL ResetDriveToNav_422610(void*, unsigned) {
    asm volatile("subl $0x4c, %%ecx\n\tleal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "leal 8(%%esp), %%esp\n\tret $4" : : "i"(&RoadPlacementEntry::Reset));
}
__attribute__((naked)) unsigned char NFS_THISCALL ResetVehicleToRoadNav_422690(void*, void*) {
    asm volatile("subl $0x4c, %%ecx\n\tleal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "leal 8(%%esp), %%esp\n\tret $4" : : "i"(&RoadPlacementEntry::FromNavigation));
}
__attribute__((naked)) unsigned char NFS_THISCALL ResetVehicleToRoadNav_4226e0(void*, unsigned, unsigned, unsigned) {
    asm volatile("subl $0x4c, %%ecx\n\tleal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "leal 8(%%esp), %%esp\n\tret $12" : : "i"(&RoadPlacementEntry::FromSegment));
}
unsigned char NFS_THISCALL ResetVehicleToRoadPos_422730(void* self, const void* point, const void* heading) {
    return reinterpret_cast<AIVehicle*>(static_cast<unsigned char*>(self) - 0x4c)->PlaceAtRoadPosition(point, heading);
}
}
NFS_BIND_CODE(0x00422610, nfs::ai::ResetDriveToNav_422610);
NFS_DIAGNOSTIC_CODE(0x00422610, nfs::ai::ResetDriveToNav_422610);
NFS_BIND_CODE(0x00422690, nfs::ai::ResetVehicleToRoadNav_422690);
NFS_DIAGNOSTIC_CODE(0x00422690, nfs::ai::ResetVehicleToRoadNav_422690);
NFS_BIND_CODE(0x004226e0, nfs::ai::ResetVehicleToRoadNav_4226e0);
NFS_DIAGNOSTIC_CODE(0x004226e0, nfs::ai::ResetVehicleToRoadNav_4226e0);
NFS_BIND_CODE(0x00422730, nfs::ai::ResetVehicleToRoadPos_422730);
NFS_DIAGNOSTIC_CODE(0x00422730, nfs::ai::ResetVehicleToRoadPos_422730);
