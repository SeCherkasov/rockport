#include "game/sim/rigid_body_budget.h"
#if defined(__i386__)
#include "game/sim/interface_registry.h"
#include "game/sim/smackable_physics_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim::detail {
constinit SmackablePhysicsRegistry smackablePhysicsBindings{};
}

namespace nfs::sim {
namespace {
template <class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template <class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using PredicateFn = unsigned char NFS_THISCALL(void* self);
using ObjectFn = void* NFS_THISCALL(void* self);
using PositionFn = const float* NFS_THISCALL(void* self);
using ReleaseFn = void NFS_THISCALL(void* self);
void* FindInterface(void* object, unsigned key) {
    return static_cast<InterfaceRegistry*>(At<void*>(object, 0x4))->Find(key);
}
class LegacyBudgetSource final : public RigidBodyBudgetSource {
public:
    unsigned RigidBodyCount() const override { return NFS_OBJ(bss_009377C8); }
    unsigned SmackableCount() const override {
        return Global<const unsigned>(NFS_AT(bss_009377D0));
    }
    std::size_t CandidateCount() const override {
        return static_cast<unsigned>(SmackablePhysicsBindings().count);
    }
    bool ReadDistanceCandidate(std::size_t index, RigidBodyBudgetCandidate& result) override {
        void* const body = reinterpret_cast<void*>(SmackablePhysicsBindings().data[index]);
        if (Slot<PredicateFn>(body, 0x4)(body) != 0) return false;
        void* const rigid = FindInterface(body, CodeAddress(0x00402830u));
        if (rigid == nullptr) return false;
        void* const other = FindInterface(rigid, CodeAddress(0x004039c0u));
        if (other == nullptr) return false;
        void* const holder = Slot<ObjectFn>(rigid, 0x54)(rigid);
        if (Slot<PredicateFn>(other, 0x34)(other) == 0) return false;
        result = {rigid, Slot<PositionFn>(holder, 0x20)(holder)};
        return true;
    }
    void* ReadSheddingCandidate(std::size_t index) override {
        void* const body = reinterpret_cast<void*>(SmackablePhysicsBindings().data[index]);
        if (Slot<PredicateFn>(body, 0x4)(body) == 0) return nullptr;
        void* const rigid = FindInterface(body, CodeAddress(0x00402830u));
        return rigid != nullptr && Slot<PredicateFn>(rigid, 0x58)(rigid) != 0 ? rigid : nullptr;
    }
    void ReleaseCandidate(void* candidate) override {
        Slot<ReleaseFn>(candidate, 0x8)(candidate);
    }
};
}

// 0x006ED260: cdecl2, full unsigned 0/1, caller-owned stack arguments.
unsigned RigidBodyBudget::CanSpawn(const float* position,
                                   unsigned char highPriority) {
    LegacyBudgetSource source;
    return CanSpawnFrom(source, position, highPriority);
}
}
NFS_BIND_CODE(0x006ed260, nfs::sim::RigidBodyBudget::CanSpawn);
NFS_DIAGNOSTIC_CODE(0x006ed260, nfs::sim::RigidBodyBudget::CanSpawn);
#endif
