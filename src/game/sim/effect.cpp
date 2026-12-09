#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/sim/physics_runtime_symbols.h"
#include "game/sim/effect.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/interface_registry.h"
#include "game/sim/service_factory_registry.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {
constexpr unsigned kEffectEvent = 0x998c21c0u;
struct Lifetime {
    SimEffect* effect;
    volatile unsigned* arguments;
    volatile int stage;
    bool constructing;
};
void ReleaseLifetime(void*);
void ReleaseCredit(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage == 1) {
        state.stage = 0;
        state.effect->link.Release();
    }
    if (state.stage == 0) {
        state.stage = -1;
        void* registry = state.constructing || state.effect != nullptr
            ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(state.effect) + 8u)
            : nullptr;
        static_cast<InterfaceRegistry*>(registry)->Release();
    }
}
void ReleaseLifetime(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseLifetime, payload);
    }
}
void CopyWords(EffectWords& destination, const void* source) {
    const auto& words = *static_cast<const EffectWords*>(source);
    destination.x = words.x;
    destination.y = words.y;
    destination.z = words.z;
}
void ConstructEffect(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    SimEffect* const effect = state.effect;
    InterfaceRegistry::Initialize(&effect->registry, 1u);
    state.stage = 0;
    effect->link.table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    effect->link.registry = effect != nullptr ? &effect->registry : nullptr;
    effect->registry.Insert(CodeAddress(0x006e8160u), effect);
    effect->link.table = kSimEffectLinkTable.Address();
    effect->origin.x = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    effect->origin.y = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    effect->origin.z = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    effect->unknown2c = 0;
    effect->heading.x = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    effect->heading.y = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    const unsigned z = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    const unsigned kind = state.arguments[1];
    effect->heading.z = z;
    void* const source = reinterpret_cast<void*>(state.arguments[0]);
    effect->request = nullptr;
    effect->kind = kind;
    effect->channel = 0;
    effect->subject = nullptr;
    effect->spent = 0;
    effect->flag = 0;
    effect->variant = 0;
    effect->source = source;
    state.stage = -1;
}
void DestroyEffect(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    SimEffect* const effect = state.effect;
    effect->link.table = kSimEffectLinkTable.Address();
    state.stage = 1;
    effect->Stop();
    void* const registry = effect->link.registry;
    state.stage = 0;
    effect->link.table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    static_cast<InterfaceRegistry*>(registry)->Remove(effect);
    state.stage = -1;
    effect->registry.Release();
}
struct __attribute__((may_alias)) Description {
    unsigned volatile table;
    void* subject;
    void* source;
    unsigned kind;
    unsigned channel;
    unsigned variant;
};
static_assert(sizeof(Description) == 24);
struct PostState { SimEffect* effect; Description* description; volatile int stage; };
void PostRequest(void* payload) {
    auto& state = *static_cast<PostState*>(payload);
    state.effect->request = static_cast<EffectRequest*>(
        ServiceFactoryRegistry::Post(kEffectEvent, state.effect, state.description));
    state.stage = -1;
}
void ReleaseDescription(void* payload) {
    auto& state = *static_cast<PostState*>(payload);
    if (state.stage >= 0) {
        state.stage = -1;
        state.description->table = NFS_AT(simulationPacketBaseDispatch);
    }
}
struct __attribute__((may_alias)) FirePacket {
    unsigned volatile table;
    EffectWords origin;
    void* source;
    EffectWords heading;
    void* collection;
    void* subjectCollection;
    void* contextCollection;
    void* found;
};
static_assert(sizeof(FirePacket) == 48);
struct FireState { FirePacket* packet; volatile int stage; };
void FirePacketEvent(void* payload) {
    auto& state = *static_cast<FireState*>(payload);
    ServiceFactoryRegistry::Fire(kEffectEvent, state.packet);
    state.stage = -1;
}
void ReleaseFirePacket(void* payload) {
    auto& state = *static_cast<FireState*>(payload);
    if (state.stage >= 0) {
        state.stage = -1;
        state.packet->table = NFS_AT(simulationPacketBaseDispatch);
    }
}
}  // namespace

void EffectRequest::Cancel(bool captureTableFirst) {
    if (closed != 1) {
        if (captureTableFirst) {
            EffectRequestTable* const captured = table;
            closed = 1;
            captured->cancel(this);
        } else {
            closed = 1;
            table->cancel(this);
        }
    }
}
SimEffect* SimEffect::Initialize(void* storage, void* source, unsigned kind) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(source), kind};
    return static_cast<SimEffect*>(storage)->InitializeArguments(arguments);
}
SimEffect* SimEffect::InitializeArguments(volatile unsigned* arguments) {
    Lifetime state{this, arguments, -1, true};
    platform::RunWithRuntimeCleanup(ConstructEffect, ReleaseLifetime, &state);
    return this;
}
void SimEffect::Destroy() {
    Lifetime state{this, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(DestroyEffect, ReleaseLifetime, &state);
}
void NFS_THISCALL SimEffect::ReleaseStorage(void* storage) {
    static_cast<SimEffect*>(storage)->Destroy();
}
void SimEffect::Stop() {
    EffectRequest* const pending = request;
    if (pending != nullptr) {
        pending->Cancel(false);
        request = nullptr;
        subject = nullptr;
    }
}
bool SimEffect::PublishIfMatching(unsigned key, void* output) const {
    if (key != reinterpret_cast<unsigned>(request) || spent != 0) return false;
    auto& snapshot = *static_cast<EffectSnapshot*>(output);
    CopyWords(snapshot.origin, &origin);
    CopyWords(snapshot.heading, &heading);
    snapshot.flag = flag;
    return true;
}
void SimEffect::Set(void* subject, const void* origin, const void* heading,
                    unsigned channel, unsigned char flag, unsigned variant) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(subject),
        reinterpret_cast<unsigned>(origin), reinterpret_cast<unsigned>(heading),
        channel, flag, variant};
    SetArguments(arguments);
}
void SimEffect::SetArguments(volatile unsigned* arguments) {
    if (*reinterpret_cast<volatile unsigned char*>(arguments + 4) != 0 && source == nullptr) {
        *reinterpret_cast<volatile unsigned char*>(arguments + 4) = 0;
    }
    void* const nextSubject = reinterpret_cast<void*>(arguments[0]);
    EffectRequest* const pending = request;
    if (nextSubject == nullptr) {
        if (pending == nullptr) return;
        pending->Cancel(false);
        subject = nullptr;
        request = nullptr;
        return;
    }
    const unsigned nextVariant = arguments[5];
    const unsigned nextChannel = arguments[3];
    if (pending != nullptr && (nextSubject != subject || nextChannel != channel ||
                               nextVariant != variant)) {
        pending->Cancel(true);
        request = nullptr;
        subject = nullptr;
    }
    const void* const nextOrigin = reinterpret_cast<void*>(arguments[1]);
    CopyWords(origin, nextOrigin);
    const auto& nextHeading = *reinterpret_cast<const EffectWords*>(arguments[2]);
    heading.x = nextHeading.x;
    heading.y = nextHeading.y;
    const unsigned z = nextHeading.z;
    const unsigned char nextFlag = *reinterpret_cast<volatile unsigned char*>(arguments + 4);
    heading.z = z;
    EffectRequest* const standing = request;
    subject = nextSubject;
    channel = nextChannel;
    flag = nextFlag;
    variant = nextVariant;
    if (standing != nullptr) return;
    const unsigned capturedKind = kind;
    void* const capturedSource = source;
    Description description{NFS_AT(rdata_008B043C), nextSubject, capturedSource,
                            capturedKind, nextChannel, nextVariant};
    PostState state{this, &description, 0};
    platform::RunWithRuntimeCleanup(PostRequest, ReleaseDescription, &state);
}
void SimEffect::Fire(void* collection, const void* origin, const void* heading,
                     void* source, void* subjectCollection,
                     void* contextCollection, void* found) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(collection),
        reinterpret_cast<unsigned>(origin), reinterpret_cast<unsigned>(heading),
        reinterpret_cast<unsigned>(source), reinterpret_cast<unsigned>(subjectCollection),
        reinterpret_cast<unsigned>(contextCollection), reinterpret_cast<unsigned>(found)};
    FireArguments(arguments);
}
void SimEffect::FireArguments(volatile unsigned* arguments) {
    void* const collection = reinterpret_cast<void*>(arguments[0]);
    if (collection == nullptr) return;
    FirePacket packet;
    const auto& first = *reinterpret_cast<const EffectWords*>(arguments[1]);
    packet.origin.x = first.x;
    const unsigned originY = first.y;
    const unsigned originZ = first.z;
    packet.origin.y = originY;
    void* const capturedSource = reinterpret_cast<void*>(arguments[3]);
    packet.origin.z = originZ;
    const auto& words = *reinterpret_cast<const EffectWords*>(arguments[2]);
    packet.source = capturedSource;
    packet.heading.x = words.x;
    const unsigned y = words.y;
    const unsigned z = words.z;
    packet.heading.y = y;
    void* const subjectCollection = reinterpret_cast<void*>(arguments[4]);
    packet.heading.z = z;
    void* const found = reinterpret_cast<void*>(arguments[6]);
    packet.collection = collection;
    void* const contextCollection = reinterpret_cast<void*>(arguments[5]);
    packet.table = NFS_AT(rdata_008B03CC, 0x34u);
    packet.subjectCollection = subjectCollection;
    packet.contextCollection = contextCollection;
    packet.found = found;
    FireState state{&packet, 0};
    platform::RunWithRuntimeCleanup(FirePacketEvent, ReleaseFirePacket, &state);
}
}  // namespace nfs::sim
