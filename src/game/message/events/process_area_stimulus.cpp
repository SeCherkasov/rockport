#include "game/car/physics/vehicle_registries.h"
#include "game/message/events/arena.h"

#include <cstddef>

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {

using Answer = const unsigned char* NFS_THISCALL(void* object);
using ReadMatrix = void NFS_THISCALL(void* object, void* destination);

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    const auto* const table = *static_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn* const*>(table + offset);
}

void** ActiveObjects() {
    return *OpaqueAt<void** volatile>(
        NFS_AT(worldModelRegistry, offsetof(::nfs::array::Array, data)));
}

void** ActiveObjectsEnd(void** first) {
    const int count = *OpaqueAt<const volatile int>(
        NFS_AT(worldModelRegistry, offsetof(::nfs::array::Array, count)));
    return first + count;
}

struct __attribute__((may_alias)) StimulusNotice {
    QueuedEvent base;
    unsigned payload[3];
    unsigned target;
    unsigned reserved;
    unsigned unk_1c;
};
static_assert(sizeof(StimulusNotice) == 0x20);
static_assert(offsetof(StimulusNotice, target) == 0x14);
static_assert(offsetof(StimulusNotice, reserved) == 0x18);

}  // namespace

struct __attribute__((may_alias)) ProcessAreaStimulusEvent {
    QueuedEvent base;
    unsigned payload[3];
    float radius;
    float center[4];
    unsigned unk_28;
    unsigned unk_2c;

    static ProcessAreaStimulusEvent* NFS_THISCALL DeleteEntry(
        ProcessAreaStimulusEvent* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer));

private:
    struct Dispatch {
        ProcessAreaStimulusEvent* event;
        void** first;
        void** end;
        float reach;
        float center[4];
    };
    void Destroy();
    void QueueNotice(const unsigned char* answer);
    static void NotifyWithinArea(void* payload);
    static void RestoreBase(void* payload);
};
static_assert(sizeof(ProcessAreaStimulusEvent) == 0x30);
static_assert(offsetof(ProcessAreaStimulusEvent, radius) == 0x14);
static_assert(offsetof(ProcessAreaStimulusEvent, center) == 0x18);

void ProcessAreaStimulusEvent::QueueNotice(const unsigned char* answer) {
    auto* const notice = reinterpret_cast<volatile StimulusNotice*>(
        EventArena::ReserveRecord(sizeof(StimulusNotice)));
    if (notice == nullptr) return;

    // 62FB30 snapshots every source before touching the reserved record.
    using AliasWord = unsigned __attribute__((may_alias));
    const auto target = *reinterpret_cast<const volatile AliasWord*>(answer + 8);
    const auto& source = static_cast<const volatile ProcessAreaStimulusEvent&>(*this);
    const unsigned third = source.payload[2];
    const unsigned second = source.payload[1];
    const unsigned first = source.payload[0];

    notice->base.bytes = sizeof(StimulusNotice);
    notice->base.vtable = NFS_AT(rdata_008A71EC, offsetof(copy::Rdata_008A71EC, field_18));
    notice->payload[0] = first;
    notice->payload[1] = second;
    notice->payload[2] = third;
    notice->target = target;
    notice->reserved = 0;
}

void ProcessAreaStimulusEvent::NotifyWithinArea(void* payload) {
    auto& work = *static_cast<Dispatch*>(payload);
    auto** end = work.end;
    for (auto** cursor = work.first; cursor != end; ++cursor) {
        void* const object = *cursor;
        const auto* const answer = Slot<Answer>(object, 0x1c)(object);
        if (answer != nullptr) {
            float matrix[16];
            Slot<ReadMatrix>(object, 0x3c)(object, matrix);
            // 62FAE2 subtracts in wide precision; it adds z, x, then y.
            const long double dy = static_cast<long double>(matrix[13]) - work.center[1];
            const long double dx = static_cast<long double>(matrix[12]) - work.center[0];
            const long double dz = static_cast<long double>(matrix[14]) - work.center[2];
            if (dz * dz + dx * dx + dy * dy < work.reach) {
                work.event->QueueNotice(answer);
            }
        }
        end = ActiveObjectsEnd(ActiveObjects());
    }
}

void ProcessAreaStimulusEvent::RestoreBase(void* payload) {
    auto& work = *static_cast<Dispatch*>(payload);
    // Native unwind state 0 invokes 8780C0, which resets the saved event's base.
    work.event->base.ResetBase();
}

void ProcessAreaStimulusEvent::Destroy() {
    auto& fields = static_cast<volatile ProcessAreaStimulusEvent&>(*this);
    fields.base.vtable = NFS_AT(rdata_008A71D4, offsetof(copy::Rdata_008A71D4, field_10));
    const float distance = fields.radius;
    auto** const first = ActiveObjects();
    const volatile float roundedReach = distance * distance;
    Dispatch work{this, first, nullptr, roundedReach, {}};
    __builtin_memcpy(work.center, center, sizeof(center));
    work.end = ActiveObjectsEnd(first);
    platform::RunWithRuntimeCleanup(NotifyWithinArea, RestoreBase, &work);
}

ProcessAreaStimulusEvent* NFS_THISCALL ProcessAreaStimulusEvent::DeleteEntry(
    ProcessAreaStimulusEvent* self, unsigned flags) {
    self->Destroy();
    const auto lowFlags = *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((lowFlags & 1u) != 0) EventArena::Retire(self->base);
    return self;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0063ad00, nfs::message::ProcessAreaStimulusEvent::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0063ad00, nfs::message::ProcessAreaStimulusEvent::DeleteEntry);
