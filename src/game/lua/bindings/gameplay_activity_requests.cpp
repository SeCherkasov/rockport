#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/message/events/event_record_storage.h"
#include "game/lua/bindings/gameplay_activity_requests.h"
#include "game/message/events/arena.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

// Accepted event constructors retain ownership of their layout and queue policy.
namespace nfs::message {
void* NFS_THISCALL Construct_623a90(void* self, void* payload,
                                  unsigned second, unsigned third);
void* NFS_THISCALL Construct_6245a0(void* self, void* activity);
void* NFS_THISCALL FadeScreenOn_62c9a0(void* storage, unsigned char kind);
}
namespace nfs::world { void StoreScalar_7696b0(float value); }

namespace nfs::lua {

struct GameplayActivityRequests::Request {
    EventKind kind;
    unsigned bytes;
    unsigned volatile* actual;
    FrontendDestination destination;
    const char* package;
    void* volatile allocation;
    volatile bool constructionArmed;
};

void GameplayActivityRequests::ConstructRequest(void* payload) {
    auto& request = *static_cast<Request*>(payload);
    void* const event = message::EventArena::Allocate(request.bytes);
    request.allocation = event;
    if (event == nullptr) return;
    request.constructionArmed = true;

    // The arena retains normal events. If construction unwinds, the native
    // owner instead accounts this allocation through its armed single credit.
    switch (request.kind) {
    case EventKind::EnterTrigger:
        ::nfs::message::EventRecordStorage::InitializeOne(
            event,
            NFS_AT_INT(rdata_008A6B64, __builtin_offsetof(::nfs::copy::Rdata_008A6B64, field_0C)),
            reinterpret_cast<void*>(*request.actual));
        break;
    case EventKind::ExitTrigger:
        ::nfs::message::EventRecordStorage::InitializeOne(
            event,
            NFS_AT_INT(rdata_008A6B78, __builtin_offsetof(::nfs::copy::Rdata_008A6B78, field_18)),
            reinterpret_cast<void*>(*request.actual));
        break;
    case EventKind::ReloadWorld:
        message::Construct_6245a0(event, reinterpret_cast<void*>(*request.actual));
        break;
    case EventKind::Pause:
        message::Construct_623a90(event, nullptr, 0u, 0u);
        break;
    case EventKind::Frontend:
        ::nfs::frontend::QuitToFrontendEvent::ConstructEntry(event, static_cast<unsigned>(request.destination),
                                request.package);
        break;
    case EventKind::Fade:
        message::FadeScreenOn_62c9a0(event, 0u);
        break;
    }
    request.constructionArmed = false;
}

void GameplayActivityRequests::UnwindRequest(void* payload) {
    auto& request = *static_cast<Request*>(payload);
    if (request.constructionArmed) {
        request.constructionArmed = false;
        message::EventArena::Account(request.allocation);
    }
}

void GameplayActivityRequests::CreateIncoming(
    unsigned volatile* actual, EventKind kind) {
    // The incoming pointer still names the caller's original word. It is read
    // in ConstructRequest only after allocation succeeds, as in all three entries.
    Request request{kind, 0xcu, actual, FrontendDestination::SafeHouse,
                    nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructRequest, UnwindRequest, &request);
}

void GameplayActivityRequests::Pause() {
    Request request{EventKind::Pause, 0x14u, nullptr,
                    FrontendDestination::SafeHouse, nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructRequest, UnwindRequest, &request);
}

void GameplayActivityRequests::RequestFrontend(
    FrontendDestination destination, const char* package) {
    Request request{EventKind::Frontend, 0x10u, nullptr, destination,
                    package, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructRequest, UnwindRequest, &request);
}

void GameplayActivityRequests::ReturnToCarLot() {
    // The time reset precedes even a failed frontend event allocation.
    world::StoreScalar_7696b0(0.0f);
    RequestFrontend(FrontendDestination::CarLot,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D998)));
}

void GameplayActivityRequests::ReturnToSafeHouse() {
    RequestFrontend(FrontendDestination::SafeHouse,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D1F0)));
}

void GameplayActivityRequests::Fade() {
    Request request{EventKind::Fade, 0xcu, nullptr,
                    FrontendDestination::SafeHouse, nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructRequest, UnwindRequest, &request);
}

} // namespace nfs::lua
