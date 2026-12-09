#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/navigation/vehicle_collision_navigation_interfaces.h"
#include "game/world/roads/wroadnav.h"
#include "core/fill.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::ai {
// Existing 0x00410C50 boundary: six caller-cleaned words, no FP transport.
void Forward_410c50(float, void*, void*, void*, void*, void*);
}
namespace nfs::ai {
using namespace collisionnav;
struct AIVehicle::CollisionSampling {
    void* source;
    const volatile unsigned* amount;
    unsigned frame[16];
    unsigned position[3];
};

bool AIVehicle::BeginCollisionNavigation(const volatile unsigned& amount,
                                        CollisionSampling& sampling) {
    // FCOMP precedes the state write even when that write aliases amount.
    asm volatile("flds %[amount]\n\tfcomps %[zero]"
        : : [amount] "m"(amount),
            [zero] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))
        : "memory", "st");
    static_cast<NavigatorState*>(collisionNavigator)->state = 2;
    sampling.source = collisionGeometry;
    bool positive;
    asm volatile("fnstsw %%ax\n\ttestb $0x41, %%ah"
        : "=@ccz"(positive) : : "eax", "cc", "memory");
    return positive;
}

void AIVehicle::GatherCollisionFrame(CollisionSampling& sampling) {
    void* const source = sampling.source;
    const void* const frame = Table<GeometryTable>(source)->frame(source);
    CopyWords(sampling.frame, frame, 16);
}

__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
void AIVehicle::CombineCollisionSample(CollisionSampling& sampling,
                                      void* first, void* second) {
    static_assert(offsetof(CollisionSampling, source) == 0);
    static_assert(offsetof(CollisionSampling, amount) == 4);
    static_assert(offsetof(CollisionSampling, frame) == 8);
    static_assert(offsetof(CollisionSampling, position) == 72);
    // The callback receives the output address in EAX, already pending as
    // Forward_410c50's sixth outgoing word. Keep that same cell until ADD24.
    const void* volatile frameAnchor = &sampling;
    asm volatile("" : : "m"(frameAnchor) : "memory");
    asm volatile(
        "movl 0(%%esi), %%ecx\n\t"
        "movl (%%ecx), %%edx\n\t"
        "leal 72(%%esi), %%eax\n\t"
        "pushl %%eax\n\t"
        "call *12(%%edx)\n\t"
        "movl 4(%%esi), %%edx\n\t"
        "movl (%%edx), %%ecx\n\t"
        "pushl %%eax\n\t"
        "pushl %%ebx\n\t"
        "leal 8(%%esi), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%edi\n\t"
        "pushl %%ecx\n\t"
        "call %c[combine]\n\t"
        "addl $24, %%esp"
        : : "S"(&sampling), "D"(first), "b"(second),
            [combine] "i"(&Forward_410c50)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}

void AIVehicle::SampleCollisionGeometry(CollisionSampling& sampling) {
    void* source = collisionGeometry;
    void* const second = Table<GeometryTable>(source)->second(source);
    source = collisionGeometry;
    void* const first = Table<GeometryTable>(source)->first(source);
    sampling.source = collisionGeometry;
    CombineCollisionSample(sampling, first, second);
}

void AIVehicle::InitializeCollisionNavigation(void* payload, unsigned subject) {
    ::nfs::world::WRoadNav::InitializeAtPoint(reinterpret_cast<::nfs::world::WRoadNav*>(collisionNavigator),
        static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(payload)), subject, 0, 0);
}

void* AIVehicle::CollisionNavigationArguments(const volatile unsigned* arguments) {
    CollisionSampling sampling;
    sampling.amount = arguments + 1;
    if (!BeginCollisionNavigation(arguments[1], sampling)) {
        // This path holds subject across the whole-position callback.
        unsigned subject = arguments[0];
        asm volatile("" : "+r"(subject) : : "memory");
        void* const whole = Table<GeometryTable>(sampling.source)->first(sampling.source);
        InitializeCollisionNavigation(whole, subject);
        return collisionNavigator;
    }
    GatherCollisionFrame(sampling);
    SampleCollisionGeometry(sampling);
    // The sampled path reads the original first formal after the combiner.
    unsigned subject = arguments[0];
    asm volatile("" : "+r"(subject) : : "memory");
    InitializeCollisionNavigation(sampling.position, subject);
    return collisionNavigator;
}

void* AIVehicle::CollisionNavigation(void* subject, unsigned sampleAmount) {
    const volatile unsigned arguments[2] = {
        static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(subject)), sampleAmount};
    return CollisionNavigationArguments(arguments);
}

unsigned char* AIVehicle::GetBodyReference() {
    void* const body = bodyState;
    const void* const frame = Table<BodyTable>(body)->frame(body);
    const unsigned address = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(frame));
    return reinterpret_cast<unsigned char*>(static_cast<std::uintptr_t>(address + 0x20u));
}

unsigned char AIVehicle::IsOnLegalRoad() {
    void* const vehicle = pad_4c;
    auto* const navigator = static_cast<world::WRoadNav*>(
        Table<VehicleTable>(vehicle)->navigator(vehicle));
    return navigator->IsOnLegalRoad();
}
} // namespace nfs::ai
