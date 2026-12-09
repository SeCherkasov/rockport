#include "game/frontend/original_data/window_and_text_slots.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "game/input/bindings/action_binding_storage.h"
#include "game/input/bindings/pad_registrations.h"
#include "game/input/devices/action_device.h"
#include "game/input/devices/device_runtime_slots.h"
#include "game/string/string.h"

#include "core/original.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char* text);
}

namespace nfs::input {
namespace {

template <class T>
volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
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

using Readings = void* NFS_THISCALL(void*);
using Refresh = void NFS_THISCALL(void*);

void* ReadingDevice() {
    return KindTwoInputDevice();
}

void* LatchButton(unsigned address, unsigned char raw, bool captureNext) {
    const unsigned char now = raw != 0u;
    const unsigned char before = GlobalValue<unsigned char>(address);
    GlobalValue<unsigned char>(address + 1u) = (before == 0u) & now;
    const unsigned char released = static_cast<unsigned char>((now == 0u) & before);
    void* const next = captureNext ? ReadingDevice() : nullptr;
    GlobalValue<unsigned char>(address + 2u) = released;
    GlobalValue<unsigned char>(address) = now;
    return next;
}

// The current value is spilled to float before the ordered comparison;
// the candidate remains wide until the selected value is stored.
void SelectBindingValue(volatile float& destination, long double candidate) {
    long double current;
    __asm__ volatile("flds %1" : "=t"(current) : "m"(destination));
    volatile float previous;
    __asm__ volatile("fsts %1" : "+t"(current), "=m"(previous));
    destination = current > candidate ? static_cast<long double>(previous) : candidate;
}

using AliasWord __attribute__((may_alias)) = unsigned;

constexpr unsigned kCaptureAxisReference = 0x004u / sizeof(unsigned);
constexpr unsigned kCaptureThirdReference = 0x214u / sizeof(unsigned);

void* CaptureSnapshotStorage() {
    return captureSnapshot;
}

void ResetCaptureReferences() {
    volatile unsigned* const snapshot = captureSnapshot;
    snapshot[kCaptureAxisReference] = 0xffffu;
    snapshot[kCaptureThirdReference] = 0xffffu;
}

void CopySnapshot(void* destination, const void* source, unsigned count) {
    unsigned out = reinterpret_cast<unsigned>(destination);
    unsigned in = reinterpret_cast<unsigned>(source);
    for (unsigned index = 0; index < count; ++index, out += 4u, in += 4u) {
        const unsigned word = *reinterpret_cast<const volatile AliasWord*>(in);
        *reinterpret_cast<volatile AliasWord*>(out) = word;
    }
}

void ClearSnapshot(void* destination, unsigned count) {
    unsigned out = reinterpret_cast<unsigned>(destination);
    for (unsigned index = 0; index < count; ++index, out += 4u) {
        *reinterpret_cast<volatile AliasWord*>(out) = 0u;
    }
}

}  // namespace

void ActionDevice::Update() {
    auto* const fields = static_cast<volatile ActionDevice*>(this);
    if (fields->channel != 0u || GlobalValue<unsigned>(NFS_AT(frontendWindowActive)) == 0u) {
        return;
    }
    if (fields->capturingBinding != 0u) {
        PollBindingCapture();
        return;
    }
    float* const current = fields->currentValues;
    float* const previous = fields->previousValues;
    ::nfs::memory::PlatformBlockTransfers::Copy(previous, current, 0x400u);
    if (RegisteredKeyboard() == nullptr) {
        return;
    }

    void* device = ReadingDevice();
    void* reading = Slot<Readings>(device, 4u)(device);
    const unsigned delta = Field<unsigned>(reading, 8u);
    device = ReadingDevice();
    GlobalValue<unsigned>(NFS_AT(bss_0091F148)) = delta;
    reading = Slot<Readings>(device, 4u)(device);
    device = ReadingDevice();
    Field<unsigned>(reading, 8u) = 0u;
    reading = Slot<Readings>(device, 4u)(device);
    device = LatchButton(NFS_AT(bss_0091F1D4), Field<unsigned char>(reading, 0xcu), true);
    reading = Slot<Readings>(device, 4u)(device);
    device = LatchButton(NFS_AT(bss_0091F1DC), Field<unsigned char>(reading, 0xdu), true);
    reading = Slot<Readings>(device, 4u)(device);
    LatchButton(NFS_AT(bss_0091F14C), Field<unsigned char>(reading, 0xeu), false);
    DeviceRegistry::DrainEvents();

    unsigned cell = reinterpret_cast<unsigned>(fields->currentValues);
    unsigned binding = reinterpret_cast<unsigned>(
        &ActionBindingTable::Global().Record(0u).keyboard[0]);
    int row = 0;
    do {
        *reinterpret_cast<volatile AliasWord*>(cell) = 0u;
        for (int column = 0; column < 4; ++column) {
            if (GlobalValue<unsigned>(binding + static_cast<unsigned>(column) * 12u) != 0u) {
                const long double candidate =
                    ActionBindingTable::Global().Evaluate(row, column);
                SelectBindingValue(*reinterpret_cast<volatile float*>(cell), candidate);
            }
        }
        cell += 4u;
        binding += 0x34u;
        ++row;
    } while (row < static_cast<int>(ActionBindingTable::kActionCount));
}

void ActionDevice::ResetActions() {
    auto* const fields = static_cast<volatile ActionDevice*>(this);
    if (fields->channel != 0u) {
        return;
    }
    GlobalValue<unsigned char>(NFS_AT(bss_0091F1D6)) = 0u;
    GlobalValue<unsigned char>(NFS_AT(bss_0091F1D5)) = 0u;
    GlobalValue<unsigned char>(NFS_AT(bss_0091F1D4)) = 0u;
    GlobalValue<unsigned char>(NFS_AT(bss_0091F1DE)) = 0u;
    GlobalValue<unsigned char>(NFS_AT(bss_0091F1DD)) = 0u;
    GlobalValue<unsigned char>(NFS_AT(bss_0091F1DC)) = 0u;
    GlobalValue<unsigned char>(NFS_AT(bss_0091F14E)) = 0u;
    GlobalValue<unsigned char>(NFS_AT(bss_0091F14D)) = 0u;
    GlobalValue<unsigned char>(NFS_AT(bss_0091F14C)) = 0u;
    GlobalValue<unsigned>(NFS_AT(bss_0091F148)) = 0u;
    fields->count = 0u;

    unsigned action = reinterpret_cast<unsigned>(&ActionBindingTable::Global().Record(0u));
    unsigned rowOffset = 0u;
    unsigned valueOffset = 0u;
    do {
        float* const current = reinterpret_cast<float*>(
            reinterpret_cast<unsigned>(fields->currentValues) + valueOffset);
        float* const previous = reinterpret_cast<float*>(
            reinterpret_cast<unsigned>(fields->previousValues) + valueOffset);
        auto* const row = reinterpret_cast<volatile ActionRow*>(
            reinterpret_cast<unsigned>(fields->rows) + rowOffset);
        const char* const name =
            reinterpret_cast<const volatile ActionBinding*>(action)->name;
        row->kind = 1u;
        const unsigned hash = ::nfs::HashString(name);
        row->hash = hash;
        row->current = current;
        row->previous = previous;
        const unsigned count = fields->count;
        fields->count = count + 1u;
        action += 0x34u;
        rowOffset += 0x10u;
        valueOffset += 4u;
    } while (rowOffset < ActionBindingTable::kActionCount * sizeof(ActionRow));

    void* device = PadRegistrations::Global().slots[0];
    if (device == nullptr) {
        ClearSnapshot(CaptureSnapshotStorage(), kCaptureSnapshotWords);
    } else {
        Slot<Refresh>(device, 0x10u)(device);
        device = PadRegistrations::Global().slots[0];
        const void* const state = Slot<Readings>(device, 4u)(device);
        CopySnapshot(CaptureSnapshotStorage(), state, kCaptureSnapshotWords);
        device = PadRegistrations::Global().slots[0];
        const char* const name = reinterpret_cast<const char*>(
            reinterpret_cast<unsigned>(device) + 0x114u);
        if (::nfs::str::HashUpper(name) == 0x5fb6ccbau) {
            ResetCaptureReferences();
        }
    }
    ActionBindingTable::Global().ApplyPadDefaults();
}

unsigned char ActionDevice::FeedbackReady() {
    void* const helper = static_cast<volatile ActionDevice*>(this)->feedback;
    if (helper == nullptr) {
        return 0u;
    }
    using Ready = unsigned char NFS_THISCALL(void*);
    return Slot<Ready>(helper, 0xcu)(helper);
}

}  // namespace nfs::input
