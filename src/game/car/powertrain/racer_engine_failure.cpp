#include "game/car/powertrain/engineracer.h"
#include "game/message/events/vehicle_events.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) Word { volatile unsigned bits; };
struct EngineFailureNotice {
    EngineRacer* engine;
    message::EngineBlownEvent* event;
    bool armed;
    static void Publish(void* payload) {
        auto& notice = *static_cast<EngineFailureNotice*>(payload);
        if (notice.event != nullptr) {
            void* const owner = notice.engine->constructionOwner;
            const unsigned subject = reinterpret_cast<const volatile unsigned*>(owner)[2];
            message::EngineBlownEvent::Initialize(notice.event, subject);
        }
        notice.armed = false;
    }
    static void Discard(void* payload) {
        auto& notice = *static_cast<EngineFailureNotice*>(payload);
        if (notice.armed) {
            notice.armed = false;
            // Constructor unwind 87C690 accounts the allocated twelve bytes.
            CodeAt<void(void*, unsigned)>(0x00627420u)(notice.event, 0xcu);
        }
    }
};
}

bool EngineRacer::BlowEngine() {
    if (unk_1a4Byte != 0) return false;
    reinterpret_cast<volatile Word*>(&wobbleEndTime)->bits = 0;
    unk_1a4Byte = 1;
    EngineFailureNotice notice{this, static_cast<message::EngineBlownEvent*>(
        message::EventArena::Allocate(0xc)), true};
    platform::RunWithRuntimeCleanup(EngineFailureNotice::Publish,
                                   EngineFailureNotice::Discard, &notice);
    return true;
}

bool NFS_THISCALL EngineRacer::BlowEngineEntry(void* adjusted) {
    auto* const engine = reinterpret_cast<EngineRacer*>(
        static_cast<unsigned char*>(adjusted) - 0x78);
    return engine->BlowEngine();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a06e0, nfs::car::EngineRacer::BlowEngineEntry);
NFS_DIAGNOSTIC_CODE(0x006a06e0, nfs::car::EngineRacer::BlowEngineEntry);
