#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/message/events/behavior_transform_notice.h"
#include "game/car/physics/physicsobject.h"
#include "game/sim/object.h"
#include "platform/runtime_cleanup.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}

namespace nfs::car {
namespace {
using ReadTransform = void NFS_THISCALL(void* source, void* destination);
using ReadPosition = const unsigned* NFS_THISCALL(void* source);
using NotifyBehavior = void NFS_THISCALL(void* listener, const void* message);

template<class Function>
Function* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void* const volatile*>(object);
    return *reinterpret_cast<Function* const volatile*>(
        static_cast<unsigned char*>(table) + offset);
}

struct BehaviorTransformNotice {
    unsigned klass;
    unsigned transform[16];
    unsigned extra;
};
static_assert(sizeof(BehaviorTransformNotice) == 0x48);
static_assert(offsetof(BehaviorTransformNotice, transform) == 4);
static_assert(offsetof(BehaviorTransformNotice, extra) == 0x44);
}

struct PhysicsObject::BehaviorNoticeFrame {
    PhysicsObject* owner;
    BehaviorTransformNotice notice;
    volatile bool armed;
};

void PhysicsObject::RetireBehaviorNotice(void* payload) {
    auto& frame = *static_cast<BehaviorNoticeFrame*>(payload);
    if (frame.armed) {
        frame.armed = false;
        // Own action87ACB0→668C40 only falls back to the base notice class.
        *static_cast<volatile unsigned*>(&frame.notice.klass) =
            NFS_AT(simulationPacketBaseDispatch);
    }
}

void PhysicsObject::PostBehaviorNotice(void* payload) {
    auto& frame = *static_cast<BehaviorNoticeFrame*>(payload);
    frame.armed = true;
    void* const reply = reinterpret_cast<sim::SimObject*>(frame.owner)->PostService(
        0x998c21c0u, &frame.notice);
    static_cast<volatile PhysicsObject*>(frame.owner)->field_88 = reply;
    frame.armed = false;
    *static_cast<volatile unsigned*>(&frame.notice.klass) = NFS_AT(simulationPacketBaseDispatch);
}

void PhysicsObject::PublishBehaviorTransform(void* source) {
    unsigned transform[16];
    Slot<ReadTransform>(source, 0x40)(source, transform);

    // Transform callbacks can replace the source. The position comes from
    // the fresh cell, while the transform remains the one just filled.
    auto& fields = *static_cast<volatile PhysicsObject*>(this);
    void* const current = fields.field_78;
    const volatile unsigned* const position = Slot<ReadPosition>(current, 0x20)(current);
    transform[12] = position[0];
    transform[13] = position[1];
    transform[14] = position[2];

    const unsigned extra = fields.field_8c;
    BehaviorNoticeFrame frame;
    frame.owner = this;
    frame.armed = false;
    frame.notice.klass = ::nfs::message::kBehaviorTransformNoticeTable.Address();
    CopyWords(frame.notice.transform, transform, 16);
    frame.notice.extra = extra;
    platform::RunWithRuntimeCleanup(&PhysicsObject::PostBehaviorNotice,
                                   &PhysicsObject::RetireBehaviorNotice, &frame);
}

void PhysicsObject::DispatchBehaviorMessage(const void* message) {
    auto& fields = *static_cast<volatile PhysicsObject*>(this);
    PhysicsObjectObserverNode* const initialRing = fields.field_a0;
    auto* node = static_cast<volatile PhysicsObjectObserverNode*>(initialRing)->next;
    if (node == initialRing) return;
    do {
        void* const listener = static_cast<volatile PhysicsObjectObserverNode*>(node)->object;
        Slot<NotifyBehavior>(listener, 0x1c)(listener, message);
        node = static_cast<volatile PhysicsObjectObserverNode*>(node)->next;
    } while (node != fields.field_a0);
}

void PhysicsObject::OnBehaviorChanged(const void* message) {
    const unsigned id = *static_cast<const volatile unsigned*>(message);
    if (id == *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0092C5E0))) {
        auto& fields = *static_cast<volatile PhysicsObject*>(this);
        fields.field_78 = stl::SortedFindValue8(fields.field_30, CodeAddress(0x004039f0u));
        if (fields.field_88 == nullptr) {
            void* const source = fields.field_78;
            if (source != nullptr) PublishBehaviorTransform(source);
        }
    }
    DispatchBehaviorMessage(message);
}

// The bound table and two remaining address calls require thiscall/RET4.
// Domain callers use the regular C++ method directly. No private native frame.
void NFS_THISCALL PhysicsObjectBehaviorChangedEntry(void* self, const void* message) {
    static_cast<PhysicsObject*>(self)->OnBehaviorChanged(message);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0067b520, nfs::car::PhysicsObjectBehaviorChangedEntry);
NFS_DIAGNOSTIC_CODE(0x0067b520, nfs::car::PhysicsObjectBehaviorChangedEntry);
