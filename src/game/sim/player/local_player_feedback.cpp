#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/registered_interface.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/sim/interface_registry.h"
#include "game/sim/player/local_player.h"

#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
float AbsoluteValue(float);
float Clamp_401d70(float, float, float);
}
namespace nfs::sim {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void* volatile*>(object);
    return At<Fn*>(table, offset);
}
using Plain = void NFS_THISCALL(void*);
using Ask = unsigned char NFS_THISCALL(void*);
using Word = unsigned NFS_THISCALL(void*);
using Object = void* NFS_THISCALL(void*);
using Take = void NFS_THISCALL(void*, void*);
using Flag = void NFS_THISCALL(void*, unsigned char);
using AskAt = unsigned char NFS_THISCALL(void*, unsigned);
using WordAt = unsigned NFS_THISCALL(void*, unsigned);
using ObjectAt = void* NFS_THISCALL(void*, unsigned);
using RealAt = long double NFS_THISCALL(void*, unsigned);
using Real = long double NFS_THISCALL(void*);
using Convert = void* NFS_THISCALL(void*, float);
using Wheel = void NFS_THISCALL(void*, unsigned char, void*, float);
using Shift = void NFS_THISCALL(void*, float, int, unsigned);
using Query = unsigned char NFS_THISCALL(void*, void**);
using Clamp = float(float, float, float);

struct __attribute__((may_alias)) FeedbackRecord {
    unsigned char unknown0[0x14];
    volatile unsigned word;
};
static_assert(offsetof(FeedbackRecord, word) == 0x14);

// The two partial Attrib::Instance locals are observed as 20 bytes each.
// Their constructors own their initialization; no padding is synthesized.
struct WheelFeedback {
    LocalPlayer* player;
    void* vehicle;
    void* suspension;
    void* speed;
    unsigned index;
    alignas(4) unsigned char held[0x14];
    alignas(4) unsigned char surface[0x14];
    volatile unsigned heldFlags;
    volatile int stage;
};
void ReleaseWheelSurfaces(void*);
void ReleaseSurfaceCredit(void* payload) {
    auto& wheel = *static_cast<WheelFeedback*>(payload);
    const int stage = wheel.stage;
    if (stage == 2 || stage == 1) {
        wheel.stage = stage == 2 ? -1 : 0;
        reinterpret_cast<attrib::CollectionHandle*>(wheel.surface)->Release();
    } else {
        wheel.stage = -1;
        const unsigned flags = wheel.heldFlags;
        if ((flags & 1u) != 0u) {
            wheel.heldFlags = flags & ~1u;
            reinterpret_cast<attrib::CollectionHandle*>(wheel.held)->Release();
        }
    }
}
void ReleaseWheelSurfaces(void* payload) {
    auto& wheel = *static_cast<WheelFeedback*>(payload);
    if (wheel.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseSurfaceCredit, ReleaseWheelSurfaces, payload);
    }
}
void FeedWheel(void* payload) {
    auto& wheel = *static_cast<WheelFeedback*>(payload);
    bool active = false;
    void* part;
    if (static_cast<::nfs::sim::RegisteredInterface*>(wheel.vehicle)->FindAndPublishKey(
        ::nfs::CodeAddress(0x0068cc70u), &part) != 0 &&
        Slot<WordAt>(part, 4u)(part, wheel.index) != 0u) {
        active = true;
    }
    void* source;
    if (Slot<AskAt>(wheel.suspension, 0x24)(wheel.suspension, wheel.index) == 0) {
        source = &attrib::CollectionHandle::SharedSurface();
    } else if (active) {
        const unsigned key = 0xd929e923u;
        source = attrib::CollectionHandle::BindSurfaceKey(
            reinterpret_cast<attrib::CollectionHandle*>(wheel.held), &key);
        const unsigned flags = wheel.heldFlags;
        wheel.stage = 0;
        wheel.heldFlags = flags | 1u;
    } else {
        source = Slot<ObjectAt>(wheel.suspension, 0x44)(wheel.suspension, wheel.index);
    }
    attrib::CollectionHandle::CopySurfaceCollection(
        reinterpret_cast<attrib::CollectionHandle*>(wheel.surface),
        static_cast<const attrib::CollectionHandle*>(source));
    const unsigned flags = wheel.heldFlags;
    wheel.stage = 2;
    if ((flags & 1u) != 0u) {
        wheel.heldFlags = flags & ~1u;
        reinterpret_cast<attrib::CollectionHandle*>(wheel.held)->Release();
    }

    const float firstInput = Slot<RealAt>(wheel.suspension, 0x30)(wheel.suspension, wheel.index);
    volatile float first = Named<decltype(math::AbsoluteValue)>(&math::AbsoluteValue)(firstInput);
    const float secondInput = Slot<RealAt>(wheel.suspension, 0x38)(wheel.suspension, wheel.index);
    const long double absoluteSecond = Named<decltype(math::AbsoluteValue)>(&math::AbsoluteValue)(secondInput);
    void* const device = wheel.player->feedback;
    volatile float second = absoluteSecond;
    auto* const firstSample = Slot<Wheel>(device, 0x20);
    const unsigned char front = wheel.index < 2u;
    firstSample(device, front, wheel.surface, first);
    {
        void* const current = wheel.player->feedback;
        Slot<Wheel>(current, 0x1c)(current, front, wheel.surface, second);
    }
    {
        void* const current = wheel.player->feedback;
        // Keep the captured device table across the speed callback.
        void* const table = *static_cast<void* volatile*>(current);
        const float speed = Slot<Real>(wheel.speed, 0x98)(wheel.speed);
        At<Wheel*>(table, 0x18)(wheel.player->feedback, front, wheel.surface, speed);
    }
    wheel.stage = -1;
    reinterpret_cast<attrib::CollectionHandle*>(wheel.surface)->Release();
}
}  // namespace

void LocalPlayer::UpdateForceFeedback() {
    void* const device = feedback;
    if (device == nullptr) return;
    if (!CanDoForceFeedback()) {
        void* const current = feedback;
        Slot<Plain>(current, 4u)(current);
        return;
    }
    void* const override = steeringInput;
    if (override != nullptr && Slot<Ask>(override, 0xc)(override) != 0) {
        void* const current = steeringInput;
        Slot<Take>(current, 4u)(current, Interface(0x4c));
        return;
    }
    void* const owner = Interface(0x2c);
    void* const vehicle = Slot<Object>(owner, 0xc)(owner);
    if (vehicle == nullptr) return;
    void* const lookup = static_cast<InterfaceRegistry*>(At<void*>(vehicle, 4u))->Find(
        CodeAddress(0x00403f90u));
    if (lookup == nullptr) return;
    void* speed;
    if (static_cast<::nfs::sim::RegisteredInterface*>(vehicle)->FindAndPublishKey(
        ::nfs::CodeAddress(0x004040e0u), &speed) == 0) return;
    void* suspension;
    if (CodeAt<Query>(0x0040e4e0u)(vehicle, &suspension) == 0) return;
    void* engine;
    if (CodeAt<Query>(0x0040e4a0u)(vehicle, &engine) == 0) return;
    void* gearbox;
    if (CodeAt<Query>(0x0040e440u)(vehicle, &gearbox) == 0) return;
    {
        void* const current = feedback;
        Slot<Plain>(current, 8u)(current);
    }
    {
        void* const current = feedback;
        Slot<Plain>(current, 0x10)(current);
    }
    if (Slot<Word>(suspension, 8u)(suspension) != 0u) {
        unsigned index = 0;
        do {
            WheelFeedback wheel;
            wheel.player = this;
            wheel.vehicle = vehicle;
            wheel.suspension = suspension;
            wheel.speed = speed;
            wheel.index = index;
            wheel.heldFlags = 0;
            wheel.stage = -1;
            platform::RunWithRuntimeCleanup(FeedWheel, ReleaseWheelSurfaces, &wheel);
            ++index;
        } while (index < Slot<Word>(suspension, 8u)(suspension));
    }

    auto* const record = static_cast<FeedbackRecord*>(Slot<Object>(lookup, 8u)(lookup));
    const unsigned word = record->word;
    volatile float low = Slot<Real>(engine, 0x10)(engine);
    volatile float currentRpm = Slot<Real>(engine, 4u)(engine);
    const long double maximumRpm = Slot<Real>(engine, 8u)(engine);
    const long double span = maximumRpm - low;
    float ratio = 0.0f;
    if (span > NFS_OBJ(sharedFloatZero)) {
        const long double capturedRpm = currentRpm;
        const float capturedLow = low;
        const long double part = capturedRpm - capturedLow;
        volatile float quotient = part / span;
        volatile float clamped = Named<Clamp>(&math::Clamp_401d70)(quotient, 0.0f, 1.0f);
        ratio = clamped;
    }
    {
        void* const current = feedback;
        Slot<Shift>(current, 0x24)(current, ratio, 0, word);
    }
    {
        // The gearbox table precedes the captured feedback table.
        void* const current = feedback;
        void* const gearboxTable = *static_cast<void* volatile*>(gearbox);
        void* const feedbackTable = *static_cast<void* volatile*>(current);
        void* const value = At<Object*>(gearboxTable, 0x2c)(gearbox);
        At<Take*>(feedbackTable, 0x28)(feedback, value);
    }
    if (Slot<Ask>(engine, 0x2c)(engine) != 0) {
        void* const current = feedback;
        void* const feedbackTable = *static_cast<void* volatile*>(current);
        const long double wideShift = Slot<Real>(engine, 0x1c)(engine);
        void* const engineTable = *static_cast<void* volatile*>(engine);
        const float shift = wideShift;
        void* const value = At<Convert*>(engineTable, 0x20)(engine, shift);
        At<Take*>(feedbackTable, 0x2c)(feedback, value);
    }
    void* found;
    static_cast<::nfs::sim::RegisteredInterface*>(vehicle)->FindAndPublishKey(
        ::nfs::CodeAddress(0x00604250u), &found);
    if (found != nullptr) {
        const bool either = Slot<Ask>(found, 4u)(found) != 0 || Slot<Ask>(found, 0x10)(found) != 0;
        void* const current = feedback;
        Slot<Flag>(current, 0x30)(current, either);
    } else {
        bool moving = false;
        if (Slot<Ask>(gearbox, 0x10)(gearbox) != 0) {
            const long double speedValue = Slot<Real>(speed, 0x90)(speed);
            moving = speedValue > NFS_OBJ(earlySharedFloat0p1);
        }
        void* const current = feedback;
        Slot<Flag>(current, 0x34)(current, moving);
    }
    void* const current = feedback;
    Slot<Plain>(current, 0x14)(current);
}
}  // namespace nfs::sim
