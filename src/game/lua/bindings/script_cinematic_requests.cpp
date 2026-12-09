#include "core/original_data/shared/text_tokens.h"
#include "game/init/events/race_nis_event.h"
#include "game/math/vectors/vector_constants.h"
#include "game/lua/bindings/script_cinematic_requests.h"
#include "game/camera/controllers/camera_moment_messages.h"
#include "game/message/events/arena.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "platform/runtime_cleanup.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::str { int Compare(const char* left, const char* right); }
namespace nfs::shape5 {
template <auto Vtable>
void* NFS_THISCALL ConstructFive(void* self, void* first, void* second, void* third);
}
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void* message); }
namespace nfs::message {
unsigned* MNISComplete__GetKind(unsigned* out);
void* NFS_THISCALL Post_654af0(void* message, unsigned channel);
}

namespace nfs::lua {

struct ScriptCinematicRequests::CameraRequest {
    unsigned volatile* actual;
    const char* first;
    const char* second;
    void* volatile allocation;
    volatile bool constructionArmed;
};
struct ScriptCinematicRequests::SequenceRequest {
    unsigned volatile* actual;
    const char* name;
    void* volatile allocation;
    volatile bool constructionArmed;
};

void ScriptCinematicRequests::ConstructCamera(void* payload) {
    auto& request = *static_cast<CameraRequest*>(payload);
    void* const event = message::EventArena::Allocate(0x14u);
    request.allocation = event;
    // Native604A7B/7F captures both names after allocation even when it fails.
    request.second = reinterpret_cast<const char*>(request.actual[1]);
    request.first = reinterpret_cast<const char*>(request.actual[0]);
    request.constructionArmed = true;
    if (event != nullptr) {
        shape5::ConstructFive<NFS_COPY_LOCATION(rdata_008A6948, 0x10)>(event,
            const_cast<char*>(request.first), const_cast<char*>(request.second), nullptr);
    }
    request.constructionArmed = false;
}

void ScriptCinematicRequests::UnwindCamera(void* payload) {
    auto& request = *static_cast<CameraRequest*>(payload);
    if (!request.constructionArmed) return;
    request.constructionArmed = false;
    message::EventArena::Account(request.allocation);
}

void ScriptCinematicRequests::DeliverGameplayMoment() {
    const unsigned subject = HashString(reinterpret_cast<const char*>(NFS_AT(momentStreamEventToken)));
    const unsigned second = ::nfs::math::vectorConstants.ReadZeroWord(1);
    const unsigned third = ::nfs::math::vectorConstants.ReadZeroWord(2);
    const unsigned fourth = ::nfs::math::vectorConstants.ReadZeroWord(3);
    const unsigned first = ::nfs::math::vectorConstants.ReadZeroWord(0);
    camera::GamePlayMomentMessage storage;
    void* const reply = camera::ConstructGamePlayMoment(&storage,
        first, second, third, fourth, first, second, third, fourth,
        first, second, third, fourth, 0u, 0x76221f3du);
    static_cast<camera::GamePlayMomentMessage*>(reply)->subject = subject;
    frontend::Hermes_Message_Deliver(reply);
}

void ScriptCinematicRequests::SetCameraIncoming(unsigned volatile* actual) {
    CameraRequest request{actual, nullptr, nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructCamera, UnwindCamera, &request);
    // The held names, rather than fresh caller words, survive construction.
    if (str::Compare(request.first,
            reinterpret_cast<const char*>(NFS_AT(cinematicsResourceToken))) != 0) return;
    if (str::Compare(request.second,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089E520))) != 0) return;
    DeliverGameplayMoment();
}

void ScriptCinematicRequests::ConstructSequence(void* payload) {
    auto& request = *static_cast<SequenceRequest*>(payload);
    void* const event = message::EventArena::Allocate(0x24u);
    request.allocation = event;
    request.constructionArmed = true;
    if (event != nullptr) {
        // Only the scene name was captured before Allocate. Other five words
        // remain late reads from the original six-word incoming packet.
        const unsigned after = request.actual[5];
        const unsigned before = request.actual[4];
        const unsigned track = request.actual[3];
        const unsigned type = request.actual[2];
        const unsigned marker = request.actual[0];
        init::RaceNISEvent::ConstructEntry(static_cast<init::RaceNISEvent*>(event), reinterpret_cast<void*>(marker), request.name,
            reinterpret_cast<const char*>(type), 0u, track,
            reinterpret_cast<const char*>(before), reinterpret_cast<const char*>(after));
    }
    request.constructionArmed = false;
}

void ScriptCinematicRequests::UnwindSequence(void* payload) {
    auto& request = *static_cast<SequenceRequest*>(payload);
    if (!request.constructionArmed) return;
    request.constructionArmed = false;
    message::EventArena::Account(request.allocation);
}

void ScriptCinematicRequests::NotifySequenceCompleted(
    unsigned volatile* actual, const char* name) {
    // Native604C03 exposes the pending channel through the reused first formal;
    // GetKind writes its reply into that same formal, not a separate local word.
    volatile unsigned channel = 0x20d60dbfu;
    *actual = reinterpret_cast<unsigned>(&channel);
    message::MNISComplete__GetKind(const_cast<unsigned*>(actual));
    struct FinishedSequence {
        unsigned kind, recipient, bytes, unk0c;
        const char* name;
    } finished{*actual, 0u, 0x14u, 0u, name};
    static_assert(sizeof(FinishedSequence) == 0x14);
    message::Post_654af0(&finished, channel);
}

void ScriptCinematicRequests::PlaySequenceIncoming(unsigned volatile* actual) {
    const unsigned char inFrontend =
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091E140));
    const char* const name = reinterpret_cast<const char*>(actual[1]);
    if (inFrontend != 0 || name == nullptr ||
        *reinterpret_cast<const volatile char*>(name) == '\0') {
        NotifySequenceCompleted(actual, name);
        return;
    }
    SequenceRequest request{actual, name, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructSequence, UnwindSequence, &request);
}

} // namespace nfs::lua
