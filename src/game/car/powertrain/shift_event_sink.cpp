#include "game/car/powertrain/shift_event_sink.h"
#if defined(__i386__)
#include "game/message/events/arena.h"
#include "game/message/events/event_record_storage.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
namespace nfs::car {
namespace {
struct Notice {
    const ShiftEventPayload& payload;
    void* allocation;
    bool credited;
    static void Construct(void* context) {
        auto& self = *static_cast<Notice*>(context);
        const auto& value = self.payload;
        if (value.kind == ShiftEventKind::EngineBlown) {
            CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x00621b60u)(self.allocation, value.ownerKey);
        } else if (value.kind == ShiftEventKind::PlayerShift) {
            using ConstructPlayer =
                void* NFS_THISCALL(void*, unsigned, unsigned, unsigned char, unsigned, unsigned);
            CodeAt<ConstructPlayer>(0x00623bc0u)(self.allocation, value.ownerKey, value.ratio,
                                                 static_cast<unsigned char>(value.how), value.previousGear,
                                                 unsigned(value.gear));
        } else {
            const unsigned table =
                value.kind == ShiftEventKind::PerfectShift
                    ? NFS_AT_INT(rdata_008A7128, __builtin_offsetof(::nfs::copy::Rdata_008A7128, field_10))
                    : NFS_AT_INT(rdata_008A6E1C, __builtin_offsetof(::nfs::copy::Rdata_008A6E1C, field_0C));
            message::EventRecordStorage::InitializeTwo(self.allocation, table,
                                                       reinterpret_cast<void*>(value.ownerKey),
                                                       reinterpret_cast<void*>(value.strengthBits));
        }
        self.credited = false;
    }
    static void Release(void* context) {
        auto& self = *static_cast<Notice*>(context);
        if (self.credited) {
            self.credited = false;
            if (self.payload.kind == ShiftEventKind::EngineBlown)
                CodeAt<void(void*, unsigned)>(0x00627420u)(self.allocation, 0xcu);
            else
                message::EventArena::Account(self.allocation);
        }
    }
};
void Publish(void*, const ShiftEventPayload& payload) {
    auto* allocation =
        message::EventArena::Allocate(payload.kind == ShiftEventKind::PlayerShift ? 0x1cu :
                                     payload.kind == ShiftEventKind::EngineBlown ? 0xcu : 0x10u);
    if (allocation) {
        Notice notice{payload, allocation, true};
        platform::RunWithRuntimeCleanup(Notice::Construct, Notice::Release, &notice);
    }
}
} // namespace
ShiftEventSink OriginalShiftEventSink() { return {nullptr, Publish}; }
} // namespace nfs::car
#endif
