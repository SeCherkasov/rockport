#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mixed_record_tokens.h"
#include "game/input/bindings/action_binding_runtime.h"
#include "game/input/bindings/pad_registrations.h"
#include "game/input/devices/device_runtime_slots.h"

#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::input {
namespace {

using AliasWord __attribute__((may_alias)) = unsigned;

unsigned Word(unsigned address) {
    return *reinterpret_cast<const volatile AliasWord*>(address);
}

const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    const unsigned table = Word(reinterpret_cast<unsigned>(object));
    return *reinterpret_cast<Fn* const volatile*>(table + offset);
}

void* Pad(unsigned device) {
    return PadRegistrations::Global().slots[device];
}

long double AxisValue(unsigned address, unsigned signWord) {
    const int raw = std::bit_cast<int>(Word(address));
    const long double value =
        (static_cast<long double>(Constant(NFS_AT(rdata_008A7A58))) -
         static_cast<long double>(raw)) * std::bit_cast<float>(signWord);
    if (value > Constant(NFS_AT(sharedFloatZero))) {
        return value * Constant(NFS_AT(sharedFloat0p000030518044));
    }
    return static_cast<long double>(Constant(NFS_AT(sharedFloatZero))) *
           Constant(NFS_AT(sharedFloat0p000030518044));
}

}  // namespace

long double ActionBindingTable::Evaluate(int action, int slot) {
    const long double initialZero = Constant(NFS_AT(sharedFloatZero));
    volatile float zeroSnapshot = initialZero;
    const unsigned binding = reinterpret_cast<unsigned>(this) +
        static_cast<unsigned>(action) * 0x34u + static_cast<unsigned>(slot) * 12u;
    const unsigned kind = Word(binding + 4u);
    using ReadState = const unsigned char* NFS_THISCALL(void*);
    switch (kind) {
    case 1: {
        void* const keyboard = RegisteredKeyboard();
        const unsigned key = Word(binding + 8u);
        using KeyDown = int NFS_THISCALL(void*, unsigned);
        if (Slot<KeyDown>(keyboard, 0x1cu)(keyboard, key) != 0) {
            return Constant(NFS_AT(sharedUnitAndBaseInterface));
        }
        return Constant(NFS_AT(sharedFloatZero));
    }
    case 2: {
        const unsigned device = Word(binding + 8u);
        void* const pad = Pad(device);
        if (pad == nullptr) {
            break;
        }
        const unsigned state = reinterpret_cast<unsigned>(
            Slot<ReadState>(pad, 4u)(pad));
        const unsigned part = Word(binding + 0xcu);
        const int raw = std::bit_cast<int>(Word(state + part * 4u + 0xcu));
        return static_cast<long double>(raw) *
               Constant(NFS_AT(sharedBinaryScaleOneOver128));
    }
    case 3: {
        const unsigned device = Word(binding + 8u);
        void* const pad = Pad(device);
        if (pad == nullptr) {
            break;
        }
        const unsigned state = reinterpret_cast<unsigned>(
            Slot<ReadState>(pad, 4u)(pad));
        const unsigned part = Word(binding + 0xcu);
        const unsigned hat = Word(state + 0x220u);
        bool active;
        switch (part) {
        case 0:
            active = hat == 0x7b0cu || hat == 0u || hat == 0x1194u;
            break;
        case 1:
            active = hat == 0x1194u || hat == 0x2328u || hat == 0x34bcu;
            break;
        case 2:
            active = hat == 0x34bcu || hat == 0x4650u || hat == 0x57e4u;
            break;
        case 3:
            active = hat == 0x57e4u || hat == 0x6978u || hat == 0x7b0cu;
            break;
        default:
            return zeroSnapshot;
        }
        if (active) {
            return Constant(NFS_AT(sharedUnitAndBaseInterface));
        }
        return Constant(NFS_AT(sharedFloatZero));
    }
    case 4:
    case 5:
    case 6:
    case 7: {
        const unsigned sign = kind == 5u || kind == 7u ? 0xbf800000u : 0x3f800000u;
        const unsigned device = Word(binding + 8u);
        void* const pad = Pad(device);
        if (pad == nullptr) {
            break;
        }
        const unsigned part = Word(binding + 0xcu);
        const unsigned state = reinterpret_cast<unsigned>(
            Slot<ReadState>(pad, 4u)(pad));
        const unsigned axis = part == 0u ? 0u : part == 1u ? 4u : 8u;
        return AxisValue(state + (kind <= 5u ? 0u : 0x20cu) + axis, sign);
    }
    case 8:
    case 9: {
        const unsigned sign = kind == 9u ? 0xbf800000u : 0x3f800000u;
        const unsigned device = Word(binding + 8u);
        void* const pad = Pad(device);
        if (pad == nullptr) {
            break;
        }
        const unsigned state = reinterpret_cast<unsigned>(
            Slot<ReadState>(pad, 4u)(pad));
        const unsigned part = Word(binding + 0xcu);
        return AxisValue(state + part * 4u + 0x218u, sign);
    }
    default:
        break;
    }
    return initialZero;
}

}  // namespace nfs::input
