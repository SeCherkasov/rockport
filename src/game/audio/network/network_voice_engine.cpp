#include "game/memory/allocation/heap.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/voice/voice_packet_protocol.h"
#include "game/net/voice/voice_packet_tags.h"
#include "game/net/voice/voice_datagram_endpoint.h"
#include "game/net/transport/network_word_order.h"
#include "game/audio/network/network_voice_engine.h"
#include "game/audio/device/wave_voice_controller.h"
#include "game/audio/device/audio_decoder_registry.h"
#include "game/audio/capture/wave_capture_device.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::time { unsigned TickCount(); }

namespace nfs::audio {
struct __attribute__((may_alias)) NetworkVoiceEngine::CreateArguments {
    volatile int count;
};
struct __attribute__((may_alias)) NetworkVoiceEngine::AllocateArguments {
    NetworkVoiceEngineState* volatile engine;
    const void* volatile name;
    volatile int count;
};
struct __attribute__((may_alias)) NetworkVoiceEngine::StartArguments {
    NetworkVoiceEngineState* volatile engine;
    volatile int slot;
    const void* volatile name;
    volatile unsigned address;
    volatile int port;
    volatile int localPort;
};
namespace {
using Word = unsigned __attribute__((may_alias));
void ZeroWords(void* destination, unsigned count) {
    auto* out = static_cast<volatile Word*>(destination);
    while (count != 0) { *out++ = 0; --count; }
}
void ZeroTail(void* destination, unsigned count) {
    auto* out = static_cast<volatile unsigned char*>(destination);
    while (count != 0) { *out++ = 0; --count; }
}
void CopyName(NetworkVoiceName& destination, const void* source) {
    const auto* const words = static_cast<const volatile Word*>(source);
    // Each next source word follows the preceding destination publication.
    destination.words[0] = words[0];
    destination.words[1] = words[1];
    destination.words[2] = words[2];
    destination.words[3] = words[3];
    destination.words[4] = words[4];
}
bool SameName(const NetworkVoiceName& held, const char* name) {
    const auto* left = reinterpret_cast<const volatile unsigned char*>(&held);
    const auto* right = reinterpret_cast<const volatile unsigned char*>(name);
    for (;;) {
        const unsigned char first = *left;
        const unsigned char second = *right;
        if (first != second) return false;
        if (first == 0) return true;
        ++left;
        ++right;
    }
}
NetworkVoiceSlot* SlotAt(NetworkVoiceSlot* base, unsigned offset) {
    return reinterpret_cast<NetworkVoiceSlot*>(reinterpret_cast<unsigned>(base) + offset);
}
NetworkVoiceEngineState* volatile& Singleton() {
    return *reinterpret_cast<NetworkVoiceEngineState* volatile*>(NFS_AT(bss_009C4F78));
}
using Attach = void(void*, const void*, const void*, void*);
struct __attribute__((may_alias)) LockedFrame {
    NetworkVoiceName blank;
    volatile unsigned cookie;
};
static_assert(offsetof(LockedFrame, cookie) == 0x14);
static_assert(sizeof(LockedFrame) == 0x18);
}

void NetworkVoiceEngine::Run(NetworkVoiceEngineState* engine) {
    auto* const sleep = ::nfs::platform::CaptureSleepMilliseconds();
    int passes = 0;
    while (engine->runState == 0) sleep(20);
    if (engine->runState != 1) { engine->thread = nullptr; return; }
    void* const section = engine->section;
    do {
        ::nfs::platform::EnterCriticalSection(section);
        ::nfs::net::VoicePacketProtocol::Pump(engine);
        WaveVoiceController::Tick(engine->device, passes);
        passes = static_cast<int>(static_cast<unsigned>(passes) + 1u);
        ::nfs::platform::LeaveCriticalSection(section);
        sleep(20);
    } while (engine->runState == 1);
    engine->thread = nullptr;
}

NetworkVoiceEngineState* NetworkVoiceEngine::CreateIncoming(CreateArguments& arguments) {
    static_assert(sizeof(CreateArguments) == 4);
    if (Singleton() != nullptr) return nullptr;
    auto* const engine = static_cast<NetworkVoiceEngineState*>(::nfs::memory::AllocateNetworkBlock(0x74));
    if (engine == nullptr) return nullptr;
    ZeroWords(engine, 0x1d);
    ::nfs::platform::InitializeCriticalSection(engine->section);
    engine->thread = reinterpret_cast<void*>(::nfs::platform::CreateThread(
        nullptr, 0, reinterpret_cast<unsigned>(&Run), engine, 0,
        const_cast<unsigned*>(&engine->threadId)));
    ::nfs::platform::SetThreadPriority(engine->thread, 2);
    const int count = arguments.count;
    if (AllocateVoices(engine, reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), count) < 0) {
        ::nfs::memory::HeapFree(engine);
        return nullptr;
    }
    AudioDecoderRegistry::Register(0x6c70636d,
        reinterpret_cast<const AudioDecoderFunctions*>(NFS_AT(rdata_008C8458)));
    AudioDecoderRegistry::Register(0x64766920,
        reinterpret_cast<const AudioDecoderFunctions*>(NFS_AT(rdata_008C8440)));
    void* const device = WaveVoiceController::Attach(count,
        ::nfs::CodeAddress<void*>(0x008648b0u), ::nfs::CodeAddress<void*>(0x008648e0u), engine);
    engine->device = device;
    WaveVoiceController::SetProperty(device, 0x63646563, 0x64766920);
    ::nfs::CodeAt<Attach>(0x00864ef0u)(engine,
        reinterpret_cast<const void*>(&WaveVoiceController::Receive),
        reinterpret_cast<const void*>(&WaveVoiceController::Send), engine->device);
    engine->runState = 1;
    Singleton() = engine;
    return engine;
}

int NetworkVoiceEngine::StartLockedIncoming(StartArguments& arguments) {
    static_assert(sizeof(StartArguments) == 0x18);
    static_assert(offsetof(StartArguments, name) == 8);
    LockedFrame frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    const void* name = arguments.name;
    auto* const engine = arguments.engine;
    engine->frameSamples = 0x20;
    engine->running = 1;
    if (name == nullptr) { ZeroWords(&frame.blank, 5); name = &frame.blank; }
    void* const section = engine->section;
    ::nfs::platform::EnterCriticalSection(section);
    // These original incoming words are sampled only after Enter returns.
    const int localPort = arguments.localPort;
    const int port = arguments.port;
    const unsigned address = arguments.address;
    const int slot = arguments.slot;
    const int result = Start(engine, slot, name, address, port, localPort);
    ::nfs::platform::LeaveCriticalSection(section);
    ::nfs::runtime::StackCookie::CheckNative(frame.cookie);
    return result;
}

int NetworkVoiceEngine::SetProperty(NetworkVoiceEngineState* engine, unsigned tag, int value) {
    if (tag == 0x69646576u || tag == 0x6f646576u || tag == 0x6c6f6f70u) {
        WaveVoiceController::SetProperty(engine->device, tag, value);
    } else if (tag == 0x7175616cu) {
        AudioDecoderRegistry::Control(0x7175616c, static_cast<unsigned>(value));
    } else if (tag == 0x6d696372u) {
        WaveCaptureDevice::SetGain(engine->device, value);
    } else if (tag == 0x74696d65u) {
        engine->timeout = value;
    }
    return 0;
}

int NetworkVoiceEngine::AllocateIncoming(AllocateArguments& arguments) {
    static_assert(sizeof(AllocateArguments) == 0x0c);
    static_assert(offsetof(AllocateArguments, name) == 4);
    const int count = arguments.count;
    const unsigned bytes = static_cast<unsigned>(count) * 0x45cu;
    auto* const block = static_cast<NetworkVoiceSlot*>(::nfs::memory::AllocateNetworkBlock(bytes));
    auto* const engine = arguments.engine;
    engine->voices = block;
    if (block == nullptr) return -1;
    ZeroWords(block, bytes >> 2);
    ZeroTail(reinterpret_cast<void*>(reinterpret_cast<unsigned>(block) + (bytes & ~3u)), bytes & 3u);
    const void* const source = arguments.name;
    CopyName(engine->defaultName, source);
    engine->voiceCount = count;
    engine->timeout = 0x3a98;
    return 0;
}

NetworkVoiceSlot* NetworkVoiceEngine::FindSlot(NetworkVoiceEngineState* engine, int slot, const char* name) {
    const int count = engine->voiceCount;
    if (count > 0) {
        // Native holds this scan base and count; no callback occurs in the comparison.
        NetworkVoiceSlot* const base = engine->voices;
        unsigned offset = 0;
        for (int index = 0; index < count; ++index, offset += 0x45c) {
            NetworkVoiceSlot* const voice = SlotAt(base, offset);
            if (voice->active != 0 && SameName(voice->name, name)) return nullptr;
        }
    }
    if (slot == -1) {
        if (count <= 0) return nullptr;
        NetworkVoiceSlot* const base = engine->voices;
        unsigned offset = 0;
        for (int index = 0; index < count; ++index, offset += 0x45c) {
            NetworkVoiceSlot* const voice = SlotAt(base, offset);
            if (voice->active == 0) return voice;
        }
        return nullptr;
    }
    if (slot < 0 || slot >= count) return nullptr;
    const unsigned offset = static_cast<unsigned>(slot) * 0x45cu;
    if (SlotAt(engine->voices, offset)->active != 0) {
        ReleaseVoices(engine, slot);
    }
    return SlotAt(engine->voices, offset);
}

int NetworkVoiceEngine::StartIncoming(StartArguments& arguments) {
    static_assert(offsetof(StartArguments, address) == 0x0c);
    static_assert(offsetof(StartArguments, port) == 0x10);
    static_assert(offsetof(StartArguments, localPort) == 0x14);
    const int localPort = arguments.localPort;
    auto* const engine = arguments.engine;
    if (engine->endpoint == nullptr) {
        void* const opened = ::nfs::net::VoiceDatagramEndpoint::Open(localPort);
        engine->endpoint = opened;
        if (opened == nullptr) return -1;
        engine->localPort = localPort;
    }
    if (localPort != engine->localPort) return -2;
    const unsigned peer = ::nfs::net::NetworkWordOrder::Reverse32(arguments.address);
    const int rawPort = arguments.port;
    // The held port is sampled before converted address publication, then swapped.
    arguments.address = peer;
    const unsigned short port = ::nfs::net::NetworkWordOrder::Reverse16(static_cast<unsigned short>(rawPort));
    const void* const name = arguments.name;
    const int slot = arguments.slot;
    arguments.port = static_cast<int>(port);
    NetworkVoiceSlot* const voice = FindSlot(engine, slot, static_cast<const char*>(name));
    if (voice == nullptr) return -3;
    const int index = static_cast<int>(reinterpret_cast<unsigned>(voice) -
        reinterpret_cast<unsigned>(engine->voices)) / 0x45c;
    ZeroWords(voice, 0x117);
    const unsigned freshAddress = arguments.address;
    const unsigned freshPort = static_cast<unsigned>(arguments.port);
    voice->peerAddress = freshAddress;
    voice->peerPort = freshPort;
    voice->unk24 = 0;
    voice->active = 1;
    voice->startedAt = ::nfs::time::TickCount();
    CopyName(voice->name, name);
    voice->epoch = static_cast<const volatile std::uint32_t&>(net::PacketTags().microphone);
    return index;
}
} // namespace nfs::audio
