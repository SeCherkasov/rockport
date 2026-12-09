#include "game/message/queues/input_numeric.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/interval.h"
#include <bit>
#include <cstring>

namespace nfs::message {
namespace {
unsigned Word(const void* source, unsigned offset = 0) {
    unsigned result;
    std::memcpy(&result, static_cast<const unsigned char*>(source) + offset, 4);
    return result;
}
void Store(void* destination, unsigned value) { std::memcpy(destination, &value, 4); }
#if defined(__x86_64__)
int Next(int value) { return std::bit_cast<int>(unsigned(value) + 1u); }
#endif
void ResetMapping(InputMapping& mapping) {
    for (auto* node = mapping.sentinel->next; node != mapping.sentinel; node = node->next) {
        Store(&node->previousValue, 0xbf800000u);
        Store(&node->currentValue, 0xbf800000u);
    }
}
void ResetQueue(ActionQueue& queue) {
    queue.count = 0; queue.writeCursor = -1; queue.readCursor = 0;
    if (queue.mapping) ResetMapping(*queue.mapping);
}
}

void InputMapping::RefreshValues(InputDeviceValues& device) {
    for (auto* node = sentinel->next; node != sentinel; node = node->next) {
        const int index = node->deviceIndex;
        const volatile float* value = nullptr;
        if (index >= 0 && index < device.Count()) value = device.Value(index);
        if (!value) {
            Store(&node->previousValue, 0xbf800000u);
            Store(&node->currentValue, 0xbf800000u);
        } else switch (node->kind) {
        case 0: {
            const float high = math::WithPrecision([&]<class F> {
                return math::StoreCalculation32(math::RoundCalculation<F>(
                    math::Calculation(1) - node->upperDeadzone));
            });
            node->currentValue = math::InverseLerp_401ae0(*value, node->lowerThreshold, high);
            break;
        }
        case 1: case 2: node->currentValue = *value >= 0.5f ? 1.0f : 0.0f; break;
        case 3: case 4: node->currentValue = *value >= node->lowerThreshold ? 1.0f : 0.0f; break;
        default: break;
        }
    }
}

unsigned ActionQueue::Accept(ActionQueueMessageView message, InputQueueEnvironment& environment) {
    const unsigned requestedPort = message.Port();
    if (requestedPort != unsigned(port)) return requestedPort & ~0xffu;
    if (message.Kind() != 0x88u) environment.lastActivity = environment.ticks;
    environment.replay.Record(identifier, 8, 2);
    environment.replay.Record(message.Kind(), 8, 2);
    environment.replay.Record(message.Value(), 32, 2);
    const unsigned kind = message.Kind();
    if (kind == 0x88u || kind == 0x87u) {
        ResetQueue(*this);
        deviceActive = kind == 0x87u ? 1 : 0;
        const bool wanted = int(enabled) > 0 && port >= 0 && deviceActive != 0 && mapping;
        const bool held = activeSince != 0 && activeSince != 0x7fffffffu;
        if (wanted != held) activeSince = wanted ? environment.ticks : 0u;
    } else if (kind == 0x89u) ResetQueue(*this);
    lastSampleTime = environment.ticks;
    return (PushSample(message) & ~0xffu) | 1u;
}

void ActionQueue::PollInput(InputQueueEnvironment& environment) {
    if (!mapping || enabled == 0 || port < 0) return;
    auto* const device = environment.devices.Device(port);
    if (!device) return;
    mapping->RefreshValues(*device);
    InputMapping* const bindings = mapping;
    InputBinding* const end = bindings->sentinel;
    InputBinding* group = end->next;
    InputBinding* value = group;
    if (value == end) return;
    do {
        if (value->action != group->action) group = value;
        if (value->currentValue < 0.0f) { value = value->next; continue; }
        const bool changed = math::WithPrecision([&]<class F> {
            auto moved = math::RoundCalculation<F>(math::Calculation(value->currentValue) - value->previousValue);
            if (moved < 0) moved = -moved;
            return moved > environment.gapThreshold;
        });
        if (!changed) { value = value->next; continue; }
        bool report = true;
        const unsigned kind = value->kind;
        if (kind == 0 && group != end) {
            for (auto* other = group; other != end; other = other->next) {
                if (other == value) continue;
                if (other->action != value->action) break;
                if (other->kind == 0 && other->currentValue > value->currentValue) {
                    report = false; break;
                }
            }
        }
        if (report) {
            const float now = value->currentValue, previous = value->previousValue;
            if (kind > 4) report = false;
            else if (kind == 1 || kind == 3) report = now >= .5f && previous < .5f && previous >= 0;
            else if (kind == 2 || kind == 4) report = now < .5f && previous >= .5f;
        }
        if (report) {
            // Read the current value before asking the live device for its ID.
            unsigned event[3] = {value->action, 0, Word(&value->currentValue)};
            event[1] = device->Identifier();
            if (event[0]) Accept({event}, environment);
        }
        Store(&value->previousValue, Word(&value->currentValue));
        value = value->next;
    } while (value != bindings->sentinel);
}

#if defined(__x86_64__)
unsigned ActionQueueMessageView::Kind() const { return Word(data); }
unsigned ActionQueueMessageView::Port() const { return Word(data, 4); }
unsigned ActionQueueMessageView::Value() const { return Word(data, 8); }
void InputMapping::ResetValues() { ResetMapping(*this); }
void ActionQueue::Reset() { ResetQueue(*this); }
unsigned ActionQueue::PushSample(ActionQueueMessageView sample) {
    writeCursor = Next(writeCursor);
    const int size = capacity, last = std::bit_cast<int>(unsigned(size) - 1u);
    if (writeCursor > last) writeCursor = 0;
    count = Next(count);
    if (count > size) {
        readCursor = Next(readCursor);
        if (readCursor > last) readCursor = 0;
        count = size;
    }
    auto& target = slots[unsigned(writeCursor)];
    Store(&target.kind, sample.Kind());
    const unsigned copiedPort = sample.Port();
    Store(&target.port, copiedPort);
    Store(&target.valueBits, sample.Value());
    return copiedPort;
}
bool ActionQueue::IsEmpty() const { return count == 0; }
bool ActionQueue::IsEnabled() const { return int(enabled) > 0; }
unsigned char ActionQueue::ActiveDevice() const { return port < 0 ? 0 : deviceActive; }
const ActionQueue::Slot* ActionQueue::GetAction() const { return count <= 0 ? nullptr : &slots[unsigned(readCursor)]; }
ActionQueue::Slot* ActionQueue::GetAction() { return const_cast<Slot*>(static_cast<const ActionQueue*>(this)->GetAction()); }
int ActionQueue::Advance() {
    const int held = count;
    if (held <= 0) return held;
    readCursor = Next(readCursor);
    if (readCursor > std::bit_cast<int>(unsigned(capacity) - 1u)) readCursor = 0;
    count = held - 1;
    return count;
}
#endif
} // namespace nfs::message
