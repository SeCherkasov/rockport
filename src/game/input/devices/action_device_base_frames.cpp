#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/input/devices/action_device_base.h"
#include "game/memory/runtime_memory.h"

#include "game/input/devices/action_device.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::input {
namespace {

using Count = int NFS_THISCALL(void*);
using AliasWord __attribute__((may_alias)) = unsigned;

int ReadCount(ActionDeviceBase* device) {
    void* const table = *reinterpret_cast<void* const volatile*>(device);
    auto* const count = *reinterpret_cast<Count* const volatile*>(
        reinterpret_cast<unsigned>(table) + 0x14u);
    return count(device);
}

const volatile float& FloatAt(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

}  // namespace

ActionRow* ActionDeviceBase::FindRow(int index) {
    if (index < 0 || index >= ReadCount(this)) {
        return nullptr;
    }
    ActionRow* const first = static_cast<volatile ActionDeviceBase*>(this)->rows;
    return reinterpret_cast<ActionRow*>(
        reinterpret_cast<unsigned>(first) + (static_cast<unsigned>(index) << 4));
}

bool ActionDeviceBase::HasChangedValues() {
    const int count = ReadCount(this);
    if (count <= 0) {
        return false;
    }
    auto* const fields = static_cast<volatile ActionDeviceBase*>(this);
    const unsigned previous = reinterpret_cast<unsigned>(fields->previousValues);
    const unsigned current = reinterpret_cast<unsigned>(fields->currentValues);
    for (unsigned index = 0; std::bit_cast<int>(index) < count; ++index) {
        const long double value = FloatAt(current + index * 4u);
        const long double difference =
            __builtin_fabsl(value - FloatAt(previous + index * 4u));
        if (difference > Constant(NFS_AT(earlySharedFloat0p03))) {
            return true;
        }
    }
    return false;
}

bool ActionDeviceBase::HasNonzeroValues() {
    const int count = ReadCount(this);
    if (count <= 0) {
        return false;
    }
    const unsigned current = reinterpret_cast<unsigned>(
        static_cast<volatile ActionDeviceBase*>(this)->currentValues);
    for (unsigned index = 0; std::bit_cast<int>(index) < count; ++index) {
        const long double zero = Constant(NFS_AT(sharedFloatZero));
        const long double value = FloatAt(current + index * 4u);
        if (value != zero) {
            return true;
        }
    }
    return false;
}

unsigned* ActionDeviceBase::AllocateValuesCopy() {
    const unsigned bytes = static_cast<unsigned>(ReadCount(this)) << 2;
    auto* const block = static_cast<unsigned*>(::nfs::memory::runtime::Allocate(bytes));
    unsigned index = 0;
    int count = ReadCount(this);
    while (std::bit_cast<int>(index) < count) {
        const unsigned source = reinterpret_cast<unsigned>(
            static_cast<volatile ActionDeviceBase*>(this)->currentValues);
        const unsigned word = *reinterpret_cast<const volatile AliasWord*>(
            source + index * 4u);
        *reinterpret_cast<volatile AliasWord*>(
            reinterpret_cast<unsigned>(block) + index * 4u) = word;
        ++index;
        count = ReadCount(this);
    }
    return block;
}

void ActionDeviceBase::CopyValuesFrom(const unsigned* const& source) {
    unsigned index = 0;
    int count = ReadCount(this);
    if (count <= 0) {
        return;
    }
    const unsigned sourceAddress = reinterpret_cast<unsigned>(
        static_cast<const unsigned* const volatile&>(source));
    while (std::bit_cast<int>(index) < count) {
        const unsigned destination = reinterpret_cast<unsigned>(
            static_cast<volatile ActionDeviceBase*>(this)->currentValues);
        const unsigned word = *reinterpret_cast<const volatile AliasWord*>(
            sourceAddress + index * 4u);
        *reinterpret_cast<volatile AliasWord*>(destination + index * 4u) = word;
        ++index;
        count = ReadCount(this);
    }
}

unsigned NFS_THISCALL ActionDevice::ActionCount(ActionDevice* device) {
    return static_cast<volatile ActionDevice*>(device)->count;
}

ActionDeviceInterface* NFS_THISCALL ActionDevice::BindingInterfaceOrNull(ActionDevice* device) {
    const unsigned address = reinterpret_cast<unsigned>(device);
    return address == 0u ? nullptr
        : reinterpret_cast<ActionDeviceInterface*>(address + offsetof(ActionDevice, bindingInterface));
}

VehicleForceFeedback* NFS_THISCALL ActionDevice::Feedback(ActionDevice* device) {
    return static_cast<volatile ActionDevice*>(device)->feedback;
}

}  // namespace nfs::input
