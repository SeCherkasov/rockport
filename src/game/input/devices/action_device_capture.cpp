#include "game/input/devices/action_device.h"
#include "game/input/devices/device_runtime_slots.h"

#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {

using AliasWord __attribute__((may_alias)) = unsigned;

unsigned Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile AliasWord*>(
        reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
volatile T& GlobalValue(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void* const volatile*>(object);
    return *reinterpret_cast<Fn* const volatile*>(
        reinterpret_cast<unsigned>(table) + offset);
}

using Readings = unsigned char* NFS_THISCALL(void*);
using QueueRewind = void NFS_THISCALL(void*);
using QueueNext = void* NFS_THISCALL(void*);

unsigned char* AskReadings(void* request) {
    void* const source = reinterpret_cast<void*>(Word(request, 4u));
    return Slot<Readings>(source, 4u)(source);
}

constexpr unsigned kLow = 0x200u;
constexpr unsigned kHigh = 0xfdffu;

}  // namespace

unsigned char ActionDevice::CaptureDeviceReading(void* request) {
    const unsigned kind = Word(request, 0x0cu);
    const unsigned index = Word(request, 0x10u);

    Binding reply{};

    if (kind - 1u > 5u) {
        return 0u;
    }

    if (kind == 1u) {
        reply.kind = 2u;
        reply.object = index;
        AssignBinding(request, reply);
        return 1u;
    }

    if (kind == 6u) {
        const unsigned value = Word(AskReadings(request), index * 4u + 0x220u);
        if (value == 0x2328u) {
            reply.object = 1u;
            reply.kind = 3u;
        } else if (value == 0u) {
            reply.object = 0u;
            reply.kind = 3u;
        } else if (value == 0x4650u) {
            reply.object = 2u;
            reply.kind = 3u;
        } else if (value == 0x6978u) {
            reply.kind = 3u;
            reply.object = 3u;
        } else {
            return 0u;
        }
        AssignBinding(request, reply);
        return 1u;
    }

    if (kind == 3u) {
        const unsigned char* const block = AskReadings(request);
        const unsigned span = index * 12u;
        const unsigned char* const references =
            reinterpret_cast<const unsigned char*>(NFS_AT(bss_0091F1E8) + span);

        const unsigned first = Word(block, span + 0u);
        if (first <= kLow && first != Word(references, 0u)) {
            reply.object = 0u;
            reply.kind = 4u;
            AssignBinding(request, reply);
            return 1u;
        }
        if (first >= kHigh && first != Word(references, 0u)) {
            reply.object = 0u;
            reply.kind = 5u;
            AssignBinding(request, reply);
            return 1u;
        }

        const unsigned second = Word(block, span + 4u);
        if (second <= kLow && second != Word(references, 4u)) {
            reply.object = 1u;
            reply.kind = 4u;
            AssignBinding(request, reply);
            return 1u;
        }
        if (second >= kHigh && second != Word(references, 4u)) {
            reply.object = 1u;
            reply.kind = 5u;
            AssignBinding(request, reply);
            return 1u;
        }

        const unsigned third = Word(block, span + 8u);
        if (third <= kLow && third != Word(references, 8u)) {
            reply.object = 2u;
            reply.kind = 4u;
            AssignBinding(request, reply);
            return 1u;
        }
        if (third >= kHigh && third != Word(references, 8u)) {
            reply.object = 2u;
            reply.kind = 5u;
            AssignBinding(request, reply);
            return 1u;
        }
        return 0u;
    }

    if (kind == 4u) {
        const unsigned char* const block = AskReadings(request);

        const unsigned first = Word(block, 0x20c);
        const unsigned firstReference = GlobalValue<unsigned>(NFS_AT(bss_0091F3F4));
        if (first <= kLow && first != firstReference) {
            reply.object = 0u;
            reply.kind = 6u;
            AssignBinding(request, reply);
            return 1u;
        }
        if (first >= kHigh && first != firstReference) {
            reply.object = 0u;
            reply.kind = 7u;
            AssignBinding(request, reply);
            return 1u;
        }

        const unsigned second = Word(block, 0x210);
        const unsigned secondReference = GlobalValue<unsigned>(NFS_AT(bss_0091F3F8));
        if (second <= kLow && second != secondReference) {
            reply.object = 1u;
            reply.kind = 6u;
            AssignBinding(request, reply);
            return 1u;
        }
        if (second >= kHigh && second != secondReference) {
            reply.object = 1u;
            reply.kind = 7u;
            AssignBinding(request, reply);
            return 1u;
        }

        const unsigned third = Word(block, 0x214);
        const unsigned thirdReference = GlobalValue<unsigned>(NFS_AT(bss_0091F3FC));
        if (third <= kLow && third != thirdReference) {
            reply.object = 2u;
            reply.kind = 6u;
            AssignBinding(request, reply);
            return 1u;
        }
        if (third >= kHigh && third != thirdReference) {
            reply.object = 2u;
            reply.kind = 7u;
            AssignBinding(request, reply);
            return 1u;
        }
        return 0u;
    }

    if (kind == 5u) {
        const unsigned value = Word(AskReadings(request), index * 4u + 0x218u);
        if (value <= kLow) {
            reply.kind = 8u;
        } else if (value < kHigh) {
            return 0u;
        } else {
            reply.kind = 9u;
        }
        reply.object = index;
        AssignBinding(request, reply);
        return 1u;
    }

    return 0u;
}


void ActionDevice::PollBindingCapture() {
    auto* const fields = static_cast<volatile ActionDevice*>(this);
    void* queue = ActionDispatcher();
    Slot<QueueRewind>(queue, 8u)(queue);
    queue = ActionDispatcher();
    void* request = Slot<QueueNext>(queue, 0x18u)(queue);
    while (request != nullptr) {
        void* const device = reinterpret_cast<void*>(Word(request, 4u));
        const unsigned kind = Word(device, 8u);
        if (kind == 1u) {
            const unsigned index = Word(request, 0x10u);
            if (index == 1u) {
                fields->capturingBinding = 0u;
            } else if (fields->captureMode == 1u && Word(request, 8u) == 2u) {
                const Binding value{1u, index, 0u};
                AssignBinding(request, value);
                fields->capturingBinding = 0u;
            }
        } else if (kind == 3u && fields->captureMode == 3u) {
            const unsigned type = Word(request, 8u);
            if ((type == 2u || type == 4u) && CaptureDeviceReading(request) != 0u) {
                fields->capturingBinding = 0u;
            }
        }
        queue = ActionDispatcher();
        request = Slot<QueueNext>(queue, 0x18u)(queue);
    }
}

}  // namespace nfs::input
