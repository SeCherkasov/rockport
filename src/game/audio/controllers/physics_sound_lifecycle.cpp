#include "game/audio/original_data/rev_event_names.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/controllers/physics_sound_detail.h"
#include "game/memory/allocation/heap.h"
#include "game/message/observer_slots.h"
#include "platform/runtime_cleanup.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
void* DefaultValuePtr(unsigned);
}
namespace nfs::message {
// Reuse the accepted native 4c0e00 provider; its payload order is second, first.
struct Post2_4c0e00;
template<class T> unsigned Post2(unsigned, unsigned, unsigned, unsigned);
}
namespace nfs::audio {
void NFS_THISCALL Arm_4b4390(void*, unsigned);
void NFS_THISCALL Arm_4b43d0(void*, unsigned);
using namespace physicsdetail;
namespace {
// Native constructor keeps sender/key cells pending while HashString runs.
// The key cell is replaced with EAX; the existing sender cell stays mutable.
template<auto Handler>
__attribute__((noinline, optimize("no-omit-frame-pointer")))
unsigned PostNamedMessage(PhysicsSoundController* controller, const char* name) {
    unsigned result;
    asm volatile(
        "mov %[controller],%%esi\n\t"
        "push $0\n\tsub $4,%%esp\n\t"
        "push %[name]\n\tcall %P[hash]\n\tadd $4,%%esp\n\t"
        "mov %%eax,(%%esp)\n\t"
        "push %[handler]\n\tpush %%esi\n\t"
        "call %P[post]\n\tadd $16,%%esp\n\t"
        : "=a"(result)
        : [controller] "m"(controller), [name] "m"(name),
          [handler] "i"(Handler), [hash] "i"(&::nfs::HashString),
          [post] "i"(&::nfs::message::Post2<::nfs::message::Post2_4c0e00>)
        : "ecx", "edx", "esi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

void DestroyBase(void* payload) {
    auto& self = *static_cast<PhysicsSoundController*>(payload);
    self.base.vtable = NFS_AT_INT(rdata_00896AF0);
    self.base.Destroy();
}
void DestroyAverage(void* payload) {
    static_cast<PhysicsSoundController*>(payload)->wheelAverage.Destroy();
}
void CleanupAverageAndBase(void* payload) {
    static_cast<PhysicsSoundController*>(payload)->DestroyAverageAndBase();
}
struct Construction {
    PhysicsSoundController* self;
    volatile bool baseReady;
    volatile bool averageReady;
};
void ConstructPhysics(void* payload) {
    auto& lifetime = *static_cast<Construction*>(payload);
    auto& self = *lifetime.self;
    self.base.Initialize();
    self.unk_24 = 0;
    self.base.vtable = NFS_AT_INT(rdata_00896CBC, 0x34);
    lifetime.baseReady = true;
    self.wheelAverage.Initialize(2);
    lifetime.averageReady = true;
    self.InitializeOwnedState();
    lifetime.averageReady = false;
    lifetime.baseReady = false;
}
void UnwindConstruction(void* payload) {
    auto& lifetime = *static_cast<Construction*>(payload);
    if (!lifetime.baseReady) return;
    lifetime.baseReady = false;
    if (lifetime.averageReady) {
        lifetime.averageReady = false;
        lifetime.self->DestroyAverageAndBase();
    } else DestroyBase(lifetime.self);
}
void UnsubscribeMessages(void* payload) {
    auto& self = *static_cast<PhysicsSoundController*>(payload);
    if (self.startMessage != 0) message::Unsubscribe(self.startMessage);
    if (self.resetMessage != 0) message::Unsubscribe(self.resetMessage);
}
}

PhysicsSoundController* PhysicsSoundController::Construct() {
    Construction lifetime{this, false, false};
    platform::RunWithRuntimeCleanup(ConstructPhysics, UnwindConstruction, &lifetime);
    return this;
}

void PhysicsSoundController::InitializeOwnedState() {
    startMessage = PostNamedMessage<&Arm_4b4390>(
        this, reinterpret_cast<const char*>(NFS_AT(quickRevEventName)));
    resetMessage = PostNamedMessage<&Arm_4b43d0>(
        this, reinterpret_cast<const char*>(NFS_AT(rdata_00896C7C)));
    wheelAverage.Flush(0);
    surface = 1;
    previousSurface = 1;
    scriptState = 1;
    Store(previousSlip, 0);
    Store(slip, 0);
    sliding = 0;
    Store(torqueLevel, 0x447a0000);
    Store(followedSlip, 0);
    unk_44 = 0;
    unk_ac = 0;
    unk_b4 = 0;
    unk_b0 = 0;
    Store(scriptDuration, 0x447a0000);
    scriptCursor = 0;
    torqueSpline = nullptr;
    scriptRequested = 0;
    scriptCountdown = 0;
    Store(scriptPosition, 0);
    unk_38 = 0x461c4000;
    scriptIndex = -1;
}

// 86b5a8/86b5a0: Average destruction retains the native base cleanup credit.
void PhysicsSoundController::DestroyAverageAndBase() {
    platform::RunWithRuntimeCleanup(DestroyAverage, DestroyBase, this);
}
void PhysicsSoundController::Destroy() {
    base.vtable = NFS_AT_INT(rdata_00896CBC, 0x34);
    platform::RunWithRuntimeCleanup(UnsubscribeMessages, CleanupAverageAndBase, this);
}
PhysicsSoundController* PhysicsSoundController::Delete(const volatile unsigned& flags) {
    Destroy();
    const auto& byte = reinterpret_cast<const volatile unsigned char&>(flags);
    if ((byte & 1u) != 0 && this != nullptr) memory::HeapFree(this);
    return this;
}
unsigned PhysicsSoundController::AttachSource(unsigned* source) {
    const unsigned kind = base.AttachSource(source);
    At<void*>(base.car, 0x5c) = this;
    return kind;
}

void* PhysicsSoundController::Configure() {
    void* const owner = base.owner;
    unk_44 = At<unsigned>(At<void*>(owner, 0x34), 0);
    const unsigned divisor = At<unsigned>(At<void*>(owner, 0x34), 4);
    unk_38 = divisor;
    unk_34 = At<unsigned>(At<void*>(owner, 0x34), 8);
    const float head = At<float>(At<void*>(owner, 0x34), 0xc);
    Store(slipTimer, 0);
    configurationHead = head;
    configurationRatio = static_cast<float>(
        Wide(head) / Wide(__builtin_bit_cast(float, divisor)) * Constant(NFS_AT(sharedFloat10000)));
    void* value = attrib::GetValuePtr(
        static_cast<unsigned char*>(At<void*>(owner, 0x34)) + 0x200, 0xeacb7696, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(1);
    if (*static_cast<unsigned char*>(value) != 0) base.output[11] = 0x7fff;
    return value;
}
long double PhysicsSoundController::SmoothedSlip() const { return followedSlip; }
}  // namespace nfs::audio
