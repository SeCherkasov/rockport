#include "game/time/published_clock_ticks.h"
#include "game/message/queues/actionqueue.h"
#include "game/message/queues/registry.h"

#include "core/hook.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/input/replay/session.h"
#include "game/message/queues/input_mapping.h"
#include "game/message/io_module.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/message/original_data/objects.h"

#include <cstdint>
#include <bit>
#include <new>

namespace nfs::message {
namespace {
template <class T>
T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }

unsigned ReadMessageWord(const void* data, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(data) + offset, 4);
    return value;
}

unsigned ConstructionIdentifier(const ActionQueue* queue) {
    const auto& registry = ActionQueueRegistry::Current();
    if (!replay::benchQueueIdentityV3) return registry.NextIdentifier();
    const unsigned identifier = registry.NextIdentifierExcluding(queue);
    // Channel 2 keeps its signed byte identifier and -1 frame delimiter.
    if (identifier >= 0x80u) replay::BenchFailure("manual v3 input queue identifier exceeds signed byte range");
    return identifier;
}

void RemoveRegisteredQueue(ActionQueue* queue) {
    ActionQueueRegistry::Current().Remove(queue);
}

struct RegistrationCleanup {
    ActionQueue* queue;
    volatile bool armed = true;
};

void CleanupRegistration(void* payload) {
    auto& state = *static_cast<RegistrationCleanup*>(payload);
    if (state.armed) {
        state.armed = false;
        RemoveRegisteredQueue(state.queue);
    }
}
}  // namespace

unsigned ActionQueueMessageView::Kind() const { return ReadMessageWord(data, 0); }
unsigned ActionQueueMessageView::Port() const { return ReadMessageWord(data, 4); }
unsigned ActionQueueMessageView::Value() const { return ReadMessageWord(data, 8); }


unsigned ActionQueue::PushSample(ActionQueueMessageView sample) {
    const int written = std::bit_cast<int>(static_cast<unsigned>(writeCursor) + 1u);
    writeCursor = written;
    const int size = capacity;
    const int last = std::bit_cast<int>(static_cast<unsigned>(size) - 1u);
    if (written > last) writeCursor = 0;
    const int held = std::bit_cast<int>(static_cast<unsigned>(count) + 1u);
    count = held;
    if (held > size) {
        const int read = std::bit_cast<int>(static_cast<unsigned>(readCursor) + 1u);
        readCursor = read;
        if (read > last) readCursor = 0;
        count = size;
    }
    // Keep 32-bit address arithmetic and sequential word copies. The borrowed
    // input may overlap this queue, including the control words just written.
    void* const target = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) +
        0x10u + static_cast<unsigned>(writeCursor) * sizeof(Slot));
    StoreWord(target, offsetof(Slot, kind), sample.Kind());
    const unsigned copiedPort = sample.Port();
    StoreWord(target, offsetof(Slot, port), copiedPort);
    StoreWord(target, offsetof(Slot, valueBits), sample.Value());
    return copiedPort;
}

bool ActionQueue::IsEmpty() const { return count == 0; }
bool ActionQueue::IsEnabled() const { return static_cast<int>(enabled) > 0; }
unsigned char ActionQueue::ActiveDevice() const { return port < 0 ? 0 : deviceActive; }

const ActionQueue::Slot* ActionQueue::GetAction() const {
    if (count <= 0) return nullptr;
    return reinterpret_cast<const Slot*>(reinterpret_cast<unsigned>(this) +
        0x10u + static_cast<unsigned>(readCursor) * sizeof(Slot));
}

ActionQueue::Slot* ActionQueue::GetAction() {
    return const_cast<Slot*>(static_cast<const ActionQueue*>(this)->GetAction());
}

int ActionQueue::Advance() {
    const int held = count;
    if (held <= 0) return held;
    const int cursor = std::bit_cast<int>(static_cast<unsigned>(readCursor) + 1u);
    readCursor = cursor;
    const int last = std::bit_cast<int>(static_cast<unsigned>(capacity) - 1u);
    if (cursor > last) readCursor = 0;
    count = held - 1;
    return count;
}

ActionQueue* ActionQueue::Construct(void* storage, unsigned char flag) {
    auto* const queue = ::new (storage) ActionQueue;
    ActionQueueRegistry::Current().Register(queue);
    // The original constructor writes each slot in this order.
    for (Slot& slot : queue->slots) {
        slot.kind = 0;
        slot.valueBits = 0;
        slot.port = 0;
    }
    queue->count = 0;
    queue->writeCursor = -1;
    queue->readCursor = 0;
    queue->capacity = 50;
    queue->port = -1;
    queue->enabled = 1;
    queue->mapping = nullptr;
    queue->configurationKey = 0;
    queue->liveInput = flag;
    queue->lastSampleTime = 0;
    queue->activeSince = 0;
    queue->identifier = ConstructionIdentifier(queue);
    queue->deviceActive = 0;
    queue->count = 0;
    queue->readCursor = 0;
    queue->label = reinterpret_cast<const void*>(NFS_AT(rdata_008A7E78));
    queue->writeCursor = -1;
    return queue;
}

ActionQueue* ActionQueue::Construct(void* storage, int port, unsigned config,
                                     const void* owner, unsigned char live) {
    auto* const queue = ::new (storage) ActionQueue;
    ActionQueueRegistry::Current().Register(queue);
    struct Construction : RegistrationCleanup {
        int port;
        unsigned config;
        const void* owner;
        unsigned char live;
    } operation{{queue}, port, config, owner, live};
    // State 0 starts after Enlist (648dd5); funclet 879f80 removes only
    // the registry entry, including failures during Initialize.
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<Construction*>(payload);
            ActionQueue& queue = *state.queue;
            for (Slot& slot : queue.slots) {
                slot.kind = 0;
                slot.valueBits = 0;
                slot.port = 0;
            }
            queue.count = 0;
            queue.writeCursor = -1;
            queue.readCursor = 0;
            queue.capacity = 50;
            queue.port = -1;
            queue.enabled = 1;
            queue.mapping = nullptr;
            queue.configurationKey = 0;
            queue.liveInput = state.live;
            queue.lastSampleTime = 0;
            queue.activeSince = 0;
            queue.identifier = ConstructionIdentifier(&queue);
            queue.label = state.owner;
            queue.deviceActive = 0;
            queue.count = 0;
            queue.writeCursor = -1;
            queue.readCursor = 0;
            queue.port = state.port;
            queue.Initialize(state.port, state.config);
            state.armed = false;
        },
        [](void* payload) {
            auto& state = *static_cast<Construction*>(payload);
            CleanupRegistration(static_cast<RegistrationCleanup*>(&state));
        }, &operation);
    return queue;
}

void ActionQueue::Reset() {
    count = 0;
    writeCursor = -1;
    readCursor = 0;
    InputMapping* const owner = mapping;
    if (owner == nullptr) return;
    owner->ResetValues();
}

unsigned ActionQueue::Accept(ActionQueueMessageView message) {
    const unsigned requestedPort = message.Port();
    if (requestedPort != static_cast<unsigned>(port)) return requestedPort & ~0xffu;
    if (message.Kind() != 0x88u) {
        NFS_OBJ(bss_009203F8) = *reinterpret_cast<unsigned*>(NFS_AT(publishedWallClockTicks));
    }
    replay::CurrentSession().Record(identifier, 8, 2);
    replay::CurrentSession().Record(message.Kind(), 8, 2);
    replay::CurrentSession().Record(message.Value(), 0x20, 2);
    const unsigned kind = message.Kind();
    if (kind == 0x88u || kind == 0x87u) {
        Reset();
        deviceActive = kind == 0x87u ? 1 : 0;
        RefreshState();
    } else if (kind == 0x89u) {
        Reset();
    }
    lastSampleTime = *reinterpret_cast<unsigned*>(NFS_AT(publishedWallClockTicks));
    // PushSample returns the port word it read during the final copy.
    return (PushSample(message) & ~0xffu) | 1u;
}

void ActionQueue::Replay() {
    *reinterpret_cast<unsigned char*>(NFS_AT(bss_0092038A)) = 1;
    if (!replay::CurrentSession().IsPlaying()) return;
    unsigned replayEvents = 0;
    for (int id = replay::CurrentSession().ReadSigned(8, 2); id != -1;
         id = replay::CurrentSession().ReadSigned(8, 2)) {
        if (replay::BenchEnabled() && ++replayEvents > 65536)
            replay::BenchFailure("too many input events before frame delimiter");
        ActionQueue* const queue = Opaque(ActionQueueRegistry::Current().FindIdentifier(static_cast<unsigned>(id)));
        if (replay::BenchEnabled() && !queue)
            replay::BenchFailure("unknown replay input queue");
        const unsigned kind = replay::CurrentSession().Read(8, 2);
        const unsigned value = replay::CurrentSession().Read(0x20, 2);
        const unsigned message[3] = {kind, static_cast<unsigned>(queue->port), value};
        queue->Accept({message});
    }
}

void ActionQueue::Destroy() {
    RegistrationCleanup operation{this};
    // State 0 stays armed through normal RemoveValue (646715), so its
    // failure also reaches the same removal funclet 879e10.
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<RegistrationCleanup*>(payload);
            InputMapping* const list = state.queue->mapping;
            if (list != nullptr) {
                list->Destroy();
            }
            RemoveRegisteredQueue(state.queue);
            state.armed = false;
        }, &CleanupRegistration, &operation);
}

void ActionQueue::RefreshState() {
    const bool wanted = static_cast<int>(enabled) > 0 && port >= 0 &&
                        deviceActive != 0 && mapping != nullptr;
    const unsigned held = activeSince;
    const bool set = held != 0 && held != 0x7fffffffu;
    if (wanted != set) {
        activeSince = wanted ? *reinterpret_cast<unsigned*>(
            NFS_AT(publishedWallClockTicks)) : 0u;
    }
}

void ActionQueue::SetEnabled(unsigned char wanted) {
    const unsigned state = enabled;
    if (wanted != 0) {
        if (state == 0) {
            enabled = 1;
            Reset();
        }
    } else if (state != 0) {
        enabled = 0;
        Reset();
    }
    RefreshState();
}

void ActionQueue::Initialize(int newPort, unsigned config) {
    if (newPort == port && config == configurationKey) return;
    InputMapping* const old = mapping;
    port = newPort;
    configurationKey = config;
    if (old != nullptr) {
        old->Destroy();
        mapping = nullptr;
    }
    if (newPort >= 0) {
        void* const device = InputModule::Acquire()->DeviceAt(newPort);
        if (device != nullptr) {
            attrib::Collection* const collection =
                attrib::FindCollection(0x2dee1998u, configurationKey);
            if (collection != nullptr) {
                struct Creation {
                    ActionQueue* queue;
                    void* device;
                    attrib::Collection* collection;
                    void* block = nullptr;
                    volatile bool cleanup = false;
                } creation{this, device, collection};
                // 648102 publishes the allocation before the constructor.
                // State0 remains armed through RefreshState; funclet879ee0
                // frees the raw 12-byte block through620080 on failure.
                platform::RunWithRuntimeCleanup(
                    [](void* payload) {
                        auto& state = *static_cast<Creation*>(payload);
                        state.block = memory::FastMemAlloc(
                            memory::kFastMem, 0x0c, nullptr);
                        state.cleanup = true;
                        InputMapping* value = nullptr;
                        if (state.block != nullptr) {
                            value = InputMapping::Construct(state.block, state.device, state.collection);
                        }
                        state.queue->mapping = value;
                        state.queue->RefreshState();
                        state.cleanup = false;
                    },
                    [](void* payload) {
                        auto& state = *static_cast<Creation*>(payload);
                        if (state.cleanup && state.block != nullptr) {
                            state.cleanup = false;
                            memory::FastMemFree(memory::kFastMem,
                                                state.block, 0x0c, nullptr);
                        }
                    }, &creation);
                return;
            }
        }
    }
    RefreshState();
}

void ActionQueue::SetPort(int newPort) {
    Initialize(newPort, configurationKey);
}

void ActionQueue::SetConfig(unsigned config, const void* newLabel) {
    label = newLabel;
    Initialize(port, config);
}

}  // namespace nfs::message
