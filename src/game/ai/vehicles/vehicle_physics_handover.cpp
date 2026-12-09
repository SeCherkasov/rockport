#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/hook.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
struct PhysicsInterfaceTable {
    unsigned unk_00;
    void* NFS_THISCALL (*owner)(void*);
    void* NFS_THISCALL (*state)(void*);
};
struct DetailedPhysicsTable {
    unsigned char unk_00[0x34];
    void NFS_THISCALL (*select)(void*, unsigned);
    unsigned NFS_THISCALL (*kind)(void*);
    unsigned char unk_3c[0x2c];
    unsigned char NFS_THISCALL (*adoptTransform)(void*, const void*, const void*);
    unsigned char unk_6c[0x28];
    void NFS_THISCALL (*setSpeed)(void*, unsigned);
};
struct PhysicsOwnerTable {
    unsigned char unk_00[0x54];
    void* NFS_THISCALL (*body)(void*);
};
struct PhysicsBodyTable {
    unsigned char unk_00[0x20];
    void* NFS_THISCALL (*transform)(void*);
    unsigned char unk_24[4];
    const unsigned* NFS_THISCALL (*position)(void*);
    long double NFS_THISCALL (*speed)(void*);
    unsigned char unk_30[4];
    void NFS_THISCALL (*orientation)(void*, void*);
    unsigned char unk_38[0x2c];
    void NFS_THISCALL (*restorePosition)(void*, const void*);
};
struct PhysicsComponentTable {
    unsigned char unk_00[0x10];
    void NFS_THISCALL (*notify)(void*, unsigned, unsigned);
};
struct PhysicsOwner {
    unsigned unk_00;
    void* volatile interfaces;
};
template<class T> const volatile T* Table(void* object) {
    return *reinterpret_cast<const volatile T* const volatile*>(object);
}
static_assert(offsetof(PhysicsInterfaceTable, state) == 8);
static_assert(offsetof(DetailedPhysicsTable, kind) == 0x38);
static_assert(offsetof(DetailedPhysicsTable, adoptTransform) == 0x68);
static_assert(offsetof(DetailedPhysicsTable, setSpeed) == 0x94);
static_assert(offsetof(PhysicsOwnerTable, body) == 0x54);
static_assert(offsetof(PhysicsBodyTable, position) == 0x28);
static_assert(offsetof(PhysicsBodyTable, speed) == 0x2c);
static_assert(offsetof(PhysicsBodyTable, orientation) == 0x34);
static_assert(offsetof(PhysicsBodyTable, restorePosition) == 0x64);
static_assert(offsetof(PhysicsOwner, interfaces) == 4);
}

struct AIVehicle::PhysicsHandover {
    void* target;
    void* source;
    // Native's seven-word transfer image: speed, copied XYZ, then orientation.
    // Keep the borrowed orientation and point regions adjacent across callbacks.
    struct Image {
        unsigned speed;
        unsigned point[3];
        unsigned orientation[3];
    } image;
    static_assert(sizeof(Image) == 0x1c);
    static_assert(offsetof(Image, point) == 4);
    static_assert(offsetof(Image, orientation) == 0x10);
};

bool AIVehicle::SelectDetailedPhysics(PhysicsHandover& transfer) {
    void* const interface = driver::VehicleAI(this);
    void* const first = Table<PhysicsInterfaceTable>(interface)->state(interface);
    if (Table<DetailedPhysicsTable>(first)->kind(first) != 2) return false;
    // The first kind callback may replace the state: fetch it again even when
    // the previous result was already the simple-physics implementation.
    transfer.target = Table<PhysicsInterfaceTable>(interface)->state(interface);
    if (Table<DetailedPhysicsTable>(transfer.target)->kind(transfer.target) == 2)
        Table<DetailedPhysicsTable>(transfer.target)->select(transfer.target, 1);
    return true;
}
void AIVehicle::CapturePhysicsState(PhysicsHandover& transfer) {
    void* const interface = driver::VehicleAI(this);
    void* const owner = Table<PhysicsInterfaceTable>(interface)->owner(interface);
    transfer.source = Table<PhysicsOwnerTable>(owner)->body(owner);
    const auto* const point = reinterpret_cast<const volatile Word*>(
        Table<PhysicsBodyTable>(transfer.source)->position(transfer.source));
    auto* const savedPoint = reinterpret_cast<volatile Word*>(transfer.image.point);
    savedPoint[0] = point[0];
    savedPoint[1] = point[1];
    savedPoint[2] = point[2];
    Table<PhysicsBodyTable>(transfer.source)->orientation(
        transfer.source, transfer.image.orientation);
    // This is the sole numerical operation: FSTP32 before the next table reads.
    const unsigned speed = driver::RoundedWord(
        Table<PhysicsBodyTable>(transfer.source)->speed(transfer.source));
    *reinterpret_cast<volatile Word*>(&transfer.image.speed) = speed;
}
void AIVehicle::PublishDetailedPhysics(PhysicsHandover& transfer) {
    const auto* const sourceTable = Table<PhysicsBodyTable>(transfer.source);
    const auto* const targetTable = Table<DetailedPhysicsTable>(transfer.target);
    // Both vptrs are held before mapping, but the target slot is read after
    // the callback. A callback can change either object's current table.
    void* const transform = sourceTable->transform(transfer.source);
    targetTable->adoptTransform(
        transfer.target, transform, transfer.image.orientation);
    Table<PhysicsBodyTable>(transfer.source)->restorePosition(
        transfer.source, transfer.image.point);
    const unsigned speed = *reinterpret_cast<const volatile Word*>(&transfer.image.speed);
    Table<DetailedPhysicsTable>(transfer.target)->setSpeed(transfer.target, speed);
}
void AIVehicle::NotifyDetailedPhysics() {
    auto* const owner = static_cast<PhysicsOwner*>(
        *reinterpret_cast<void* const volatile*>(&field_34));
    void* const component = stl::SortedFindValue8(owner->interfaces, CodeAddress(0x004039e0u));
    if (component != nullptr)
        Table<PhysicsComponentTable>(component)->notify(component, 4, 0x3f800000u);
}
void AIVehicle::DisableSimplePhysics() {
    PhysicsHandover transfer;
    if (!SelectDetailedPhysics(transfer)) return;
    CapturePhysicsState(transfer);
    PublishDetailedPhysics(transfer);
    NotifyDetailedPhysics();
}
void NFS_THISCALL AIVehicle_DisableSimplePhysics(void* interface) {
    reinterpret_cast<AIVehicle*>(reinterpret_cast<unsigned>(interface) - 0x4cu)
        ->DisableSimplePhysics();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00415e80, nfs::ai::AIVehicle_DisableSimplePhysics);
NFS_DIAGNOSTIC_CODE(0x00415e80, nfs::ai::AIVehicle_DisableSimplePhysics);
