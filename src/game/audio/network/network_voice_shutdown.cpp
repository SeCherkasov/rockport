#include "game/memory/allocation/heap.h"
#include "game/audio/network/network_voice_engine.h"
#include "game/net/voice/voice_datagram_endpoint.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::audio {
namespace {
NetworkVoiceEngineState* volatile& ActiveEngine() {
    return *reinterpret_cast<NetworkVoiceEngineState* volatile*>(NFS_AT(bss_009C4F78));
}
// ClearStorage resets the original 72-byte prefix, leaving device/thread fields alone.
constexpr unsigned kReleasedPrefixWords = 0x12;
static_assert(offsetof(NetworkVoiceEngineState, device) == kReleasedPrefixWords * 4);
typedef unsigned AliasWord __attribute__((may_alias));
void ResetStoragePrefix(NetworkVoiceEngineState* engine) {
    auto* const words = reinterpret_cast<volatile AliasWord*>(engine);
    for (unsigned i = 0; i < kReleasedPrefixWords; ++i) words[i] = 0;
}
} // namespace

int NetworkVoiceEngine::ClearStorage(NetworkVoiceEngineState* engine) {
    auto* const held = engine;
    ::nfs::memory::HeapFree(held->voices);
    auto* const endpoint = static_cast<net::VoiceEndpointState*>(held->endpoint);
    if (endpoint != nullptr) net::VoiceDatagramEndpoint::Close(endpoint);
    ResetStoragePrefix(held);
    return 0;
}

void NetworkVoiceEngine::StopIncoming(const volatile ControlWord* input) {
    if (ActiveEngine() == nullptr) return;
    auto* const engine = reinterpret_cast<NetworkVoiceEngineState*>(input[0]);
    engine->runState = 0;
    if (engine->thread != nullptr) {
        auto* const sleep = ::nfs::platform::CaptureSleepMilliseconds();
        do { sleep(20); } while (engine->thread != nullptr);
    }
    ::nfs::platform::DeleteCriticalSection(engine->section);
    ClearStorage(engine);
    ::nfs::memory::HeapFree(engine);
    ActiveEngine() = nullptr;
}
} // namespace nfs::audio
